// №91. Запуск DeskRig <PosadkaData> <UtugBake> с моделями героев из игры.
#include "../Source/Posadka35/PosadkaDeskStage.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <numbers>
#include <vector>

namespace
{
namespace X=PosadkaDesk;
namespace fs=std::filesystem;
using PosadkaRig::Vec;
using PosadkaFirst::Point;
constexpr double Pi=std::numbers::pi;

template<class T> void Load(T& M,const fs::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    std::vector<uint8_t> Data{std::istreambuf_iterator<char>(In),{}};
    assert(In && M.Load(Data.data(),Data.size()));
}
struct Span
{
    double Lo=1.e6,Hi=-1.e6;
    void Add(double D){assert(std::isfinite(D));Lo=std::min(Lo,D);Hi=std::max(Hi,D);}
    bool Within(double Min,double Max) const{return Min<=Lo && Lo<=Hi && Hi<=Max;}
};
Point World(const PosadkaFirst::Mark& M,Vec V)
{
    const auto P=V.UE(100);
    const double Z=M.Yaw*Pi/180.;
    return {M.X+P.X*std::cos(Z)-P.Y*std::sin(Z),M.Y+P.X*std::sin(Z)+P.Y*std::cos(Z),M.Z+P.Z};
}
}
int main(int argc,char** argv)
{
    assert(argc==3);
    PosadkaGait::Library Gait;
    PosadkaRig::Model Rig[2];
    Load(Gait,fs::path(argv[1])/"runtime/hero.gait");
    Load(Rig[0],fs::path(argv[1])/"runtime/hero.rig");
    Load(Rig[1],fs::path(argv[2])/"runtime/utug.rig");
    Span Sole,Seat[2],Tube[2],Phone,Table,Finger,Arms,Press;
    int Poses=0;
    using namespace PosadkaReunion::Gesture;
    for (int Plan:{21,22,23,24})
    {
        X::Take V{};
        V.Now=X::Phase::Entry;V.CopyHeld=V.Roma=V.Rhythm=V.Called=true;
        const int Pick=Plan==24 ? 3:Plan==22 ? 2:1;
        for (int I=0;I<57*60;++I)
        {
            const bool Friend=!X::CellView(V);
            assert(X::ActorVisible(V,Friend) && !X::ActorVisible(V,!Friend));
            const auto M=X::Where(V,Friend);
            float B[27*12]{};
            const auto Closed=X::Pose(V,Friend,Gait,Rig[Friend],B);
            ++Poses;
            assert(Closed>=0.f && Closed<=1.f);
            for (float F:B) assert(std::isfinite(F));
            for (int N:{5,9})
            {
                const float S=N==5 ? 1.f:-1.f;
                const auto A=Get(B,N).Point({S*.1803f,1.383f,-.005f});
                const auto C=Get(B,N+1).Point({S*.1803f,1.093f,-.005f});
                const auto D=Get(B,N+2).Point({S*.1803f,.838f,-.005f});
                Arms.Add(std::sqrt((A+C*(-1)).Size2())-.29);
                Arms.Add(std::sqrt((D+C*(-1)).Size2())-.255);
            }
            Span Floor,Pad,Pipe,Grab,Cell;
            const auto A=X::UtugFinger(V,false);
            const bool Hit=X::Knock(V,Friend)>.999;
            const bool Push=V.Now==X::Phase::Paper && Friend;
            const bool Sit=I%60==0;
            for (const auto& U:Rig[Friend].Parts[PosadkaRig::Body].Rest)
            {
                const int K=U.Joint[0];
                const bool Right=K==11 || K==12 || K==22 || K==24;
                const bool Left=K==7 || K==8 || K==21 || K==23;
                if (!(Right || Left || Sit) && U.P.Y>.125f) continue;
                const auto P=World(M,PosadkaRig::Bone(B,U).Point(U.P));
                Floor.Add(P.Z);
                if (Sit && P.Z<65. && std::abs(P.X-M.X)<14. && std::abs(P.Y-M.Y)<14.) Pad.Add(P.Z-(Friend ? 44.:45.14));
                if (!Right && !Left) continue;
                if (Friend && P.X>23. && P.X<102. && P.Y>-73. && P.Y<55.) Table.Add(P.Z-X::Level);
                if (P.Y>=40. && P.Y<=133.) Pipe.Add(std::hypot(P.X-X::Pipe.X,P.Z-X::Pipe.Z+3.5)-3.5);
                if (Right && Push) Grab.Add(std::hypot(P.X-A.X,P.Y-A.Y,P.Z-A.Z));
                if (Left && Friend && std::abs(P.X-X::Mobile.X)<3.27 && std::abs(P.Y-X::Mobile.Y)<7.1)
                    Cell.Add(P.Z-X::Mobile.Z-.438);
            }
            Sole.Add(Floor.Lo);
            if (Sit) Seat[Friend].Add(Pad.Lo);
            if (Hit) Tube[Friend].Add(Pipe.Lo);
            if (Pipe.Lo<1.e4) Press.Add(Pipe.Lo);
            if (Push) Finger.Add(Grab.Lo);
            if (Cell.Lo<1.e4) Phone.Add(Cell.Lo);
            const bool Enter=I==18*60 && Plan!=23;
            const bool Key=Plan==23 && (I==21*60 || I==23*60 || I==23*60+22);
            const bool Hold=I>=44*60 && I<45*60;
            V.Advance(1./60.,I+1==30*60 ? Pick:0,Key || Hold,false,Enter);
        }
        assert(V.Ready() && V.Pick==Pick && V.Matched==(Plan==23));
    }
    // Сантиметры UE, кроме отклонений длин костей (в метрах).
    // Подушка мягкого кресла продавливается под весом Утюга.
    assert(Poses==13680 && Sole.Within(-.01,.01) && Arms.Within(-1.e-5,1.e-5));
    assert(Seat[0].Within(-.1,.1) && Seat[1].Within(-1.1,.1));
    assert(Tube[0].Within(0.,.06) && Tube[1].Within(0.,.06));
    assert(Press.Lo>=0. && Phone.Lo>=0. && Phone.Lo<.14);
    assert(Table.Lo>=0. && Finger.Within(0.,.055));
    std::printf("%d poses\n",Poses);
    auto Log=[](const char* Tag,Span P){std::printf("%s %.6f ... %.6f\n",Tag,P.Lo,P.Hi);};
    Log("sole",Sole);Log("seat Hero",Seat[0]);Log("seat U",Seat[1]);Log("tube H",Tube[0]);
    Log("tube U",Tube[1]);Log("phone",Phone);Log("table",Table);Log("finger",Finger);
    Log("arms",Arms);Log("pipe minimum",Press);
}
