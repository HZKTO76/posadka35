// Из unreal/ после подготовки данных. Последний ключ только для сравнения старой версии.
// c++ -std=c++20 -O2 Tests/TrolleyStep.cpp -o Saved/TrolleyStep
// Saved/TrolleyStep Content/PosadkaData Content/PosadkaData [--baseline]
#include "../Source/Posadka35/PosadkaBillStage.h"
#include "BillReview.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string_view>
#include <vector>

namespace
{
namespace S=PosadkaBill;
using namespace PosadkaRig;
using PosadkaReunion::Gesture::Get;
using Bones=std::array<float,27*12>;

template<class T> void Load(T& Asset,const std::filesystem::path& Path)
{
    std::ifstream File(Path,std::ios::binary);
    std::vector<std::uint8_t> Bytes{std::istreambuf_iterator<char>(File),{}};
    assert(File && Asset.Load(Bytes.data(),Bytes.size()));
}

struct Stats
{
    float Drift=0,Reach=0,Low=999,Hip=999,High=-999,MinWidth=999,MaxWidth=0,Jump=0,Width=999;
    float Rise[2]{},Contact=0;
    int Frames=0;
    Vec Last[2]{};
    void Check(const S::Take& V,const Bones& B,const Section& Shoes,bool First)
    {
        for (auto F:B) assert(std::isfinite(F));
        const auto Root=S::Actor(V);
        assert(Root.Yaw==(V.Holding() ? 90.f:-90.f));
        const float Sign=V.Holding() ? 1.f:-1.f;
        const auto Pelvis=Get(B.data(),0).Point({0,.94f,0});
        Hip=std::min(Hip,Pelvis.Y*100);
        // За каждый интервал берём меньший из двух сдвигов в плоскости пола.
        // Высоту этой же обуви сверяем по вершинам после скиннинга.
        float Best=1.e4f;
        int Side=-1;
        for (int I=0;I<2;++I)
        {
            const int J=13+4*I;
            const float X=I ? -.095f:.095f;
            const auto H=Get(B.data(),J).Point({X,.94f,0});
            const auto K=Get(B.data(),J+1).Point({X,.5f,0});
            const auto A=Get(B.data(),J+2).Point({X,.08f,0});
            Reach=std::max({Reach,std::abs(std::sqrt((K+H*(-1)).Size2())-.44f)*1000,
                std::abs(std::sqrt((A+K*(-1)).Size2())-.42f)*1000});
            const Vec P{Root.X+Sign*100*A.X,Root.Y+Sign*100*A.Z,100*A.Y};
            const auto Move=P+Last[I]*(-1);
            if (!First)
            {
                const float Delta=10*std::hypot(Move.X,Move.Y);
                if (Best>Delta) {Best=Delta;Side=I;}
                Jump=std::max(Jump,10*std::sqrt(Move.Size2()));
            }
            Last[I]=P;
        }
        if (!First) Drift=std::max(Drift,Best);
        const float Spread=(Last[0].X-Last[1].X)*Sign;
        MinWidth=std::min(MinWidth,Spread);
        MaxWidth=std::max(MaxWidth,Spread);
        float Height[2]{999,999},Inside[2]{999,999};
        for (const auto& Vtx:Shoes.Rest)
        {
            const int J=Vtx.P.X<0.f;
            const auto P=Bone(B.data(),Vtx).Point(Vtx.P);
            Height[J]=std::min(Height[J],P.Y*1000);
            Inside[J]=std::min(Inside[J],P.X*(J ? -100.f:100.f));
        }
        if (Side>=0) Contact=std::max(Contact,Height[Side]);
        Width=std::min(Width,Inside[0]+Inside[1]);
        const float Floor=std::min(Height[0],Height[1]);
        Low=std::min(Low,Floor);
        High=std::max(High,Floor);
        for (int I=0;I<2;++I) Rise[I]=std::max(Rise[I],Height[I]);
        ++Frames;
    }
};
}

int main(int argc,char** argv)
{
    if (argc<3 || argc>4 || (argc==4 && std::string_view(argv[3])!="--baseline")) return 2;
    PosadkaGait::Library Gait;
    Model Actor;
    Load(Gait,std::filesystem::path(argv[1])/"runtime/hero.gait");
    Load(Actor,std::filesystem::path(argv[2])/"runtime/utug.rig");
    Section Shoes;
    for (const auto& V:Actor.Parts[Body].Rest) if (V.P.Y<=.125f) Shoes.Rest.push_back(V);
    assert(!Shoes.Rest.empty());
    std::puts("test,hz,frames,best_ankle_drift_mm,leg_error_mm,low_mm,high_mm,left_lift_mm,right_lift_mm,hip_min_cm,spread_min_cm,spread_max_cm,shoe_gap_cm,peak_step_mm,contact_mm");
    constexpr const char* Names[]{"plus_x","minus_x","front","diagonal","opposite","reverse_probe","recoil","exit1","exit2_jam"};
    for (int Case=0;Case<9;++Case)
    {
        std::vector<Bones> Reference(BillReview::Ticks/4+1);
        for (int Hz:{30,60,120})
        {
            S::Take V;
            V.Now=S::Phase::Run;
            V.Choice=2;
            V.Y=132.;
            if (Case==5) V.VY=-110.; // Тест отрицательной скорости, в игре игрок не включает заднюю передачу.
            if (Case==6) { V.Now=S::Phase::Jam; V.StopY=V.Y; }
            if (Case>=7) V=BillReview::Start();
            const int End=Case>=7 ? BillReview::Ticks:Case==4 ? 540:Case==6 ? 72:240;
            Stats M;
            bool Holding=true;
            for (int I=0;I<=End;I+=120/Hz)
            {
                Bones B{};
                S::Pose(V,Gait,Actor,B.data());
                if (I%4==0)
                {
                    auto& Ref=Reference[I/4];
                    if (Hz==30) Ref=B;
                    else assert(Ref==B);
                }
                M.Check(V,B,Shoes,I==0 || V.Holding()!=Holding);
                Holding=V.Holding();
                S::Input K{};
                if (Case<2 || Case==3) K.Side=Case==1 ? -1:1;
                if (Case==2 || Case==3) K.Gas=true;
                if (Case==4) { K.Side=I<112 || I>=308 ? 1:-1; K.Gas=I>=228 && I<364; K.Brake=I>=456; }
                if (Case>=7) K=BillReview::Keys(I,Case==7 ? 1:2,Case==8);
                V.Advance(1./Hz,K);
            }
            std::printf("%s,%d,%d,%.4f,%.5f,%.5f,%.5f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.3f\n",Names[Case],Hz,
                M.Frames,M.Drift,M.Reach,M.Low,M.High,M.Rise[0],M.Rise[1],M.Hip,M.MinWidth,M.MaxWidth,M.Width,M.Jump,M.Contact);
            if (Case>=7) assert(V.Ready() && V.Choice==Case-6);
            assert(M.Reach<.01f);
            if (argc==3)
            {
                assert(M.Drift<.01f && M.Low>-.01f && M.High<.01f && M.Contact<1.2f);
                assert(M.Width>6 && M.MinWidth>17 && M.MaxWidth<69 && M.Hip>82);
                assert(M.Jump*Hz<7300.f);
                if (Case!=6) assert(M.Rise[0]>35 && M.Rise[1]>35);
                else assert(M.Rise[0]<1 && M.Rise[1]<1);
            }
        }
    }
}
