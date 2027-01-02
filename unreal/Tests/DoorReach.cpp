// Sample the actual skinned arm in the rotating door's frame.
#include "../Source/Posadka35/PosadkaDoorway.h"
#include "../Source/Posadka35/PosadkaDoorSwing.h"
#include "../Source/Posadka35/PosadkaDoorwayPose.h"
#include "../Source/Posadka35/PosadkaFooting.h"
#include "../Source/Posadka35/PosadkaPanels.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>

namespace
{
namespace D=PosadkaDoorway;
namespace R=PosadkaRig;
template<class T> void Load(T& M,const std::filesystem::path& Path)
{
    std::ifstream File(Path,std::ios::binary);
    const std::vector<uint8_t> Bytes(std::istreambuf_iterator<char>(File),{});
    if (!File || !M.Load(Bytes.data(),Bytes.size())) throw std::runtime_error(Path.string());
}

void Measure(const PosadkaGait::Library& G,const R::Model& Hero,bool Partner,int Hz,int I)
{
    constexpr auto M=PosadkaLineup::Torp;
    const auto Axis=D::Hinge::From(I,PosadkaPanels::Cut[PosadkaPanels::Profile(M,PosadkaLineup::Cars[M].Base)]);
    const int Side=Axis.Side();
    const double X=Axis.Rear() ? -91.:8.,Y=148.5*Side;
    const auto Mark=D::Locate(M,X,Y);
    assert(I==Mark.Leaf());
    const auto& Body=Hero.Parts[R::Body];
    double Low=100.,High=-100.,Sleeve=100.,Speed=0.;
    R::Vec Last{};
    D::Pose Door;
    const int Count=2*Hz/5;
    for (int Frame=0;Frame<=2*Count;++Frame)
    {
        const double T=1.-std::abs(Frame-Count)/double(Count),K=D::Action::Ease(T);
        const auto Pull=Axis.Turn({Mark.X,Mark.Y,Mark.Z},K);
        const float Clock=1.f+float(Frame)/Hz;
        const double A=Axis.Degrees(K)*D::Hinge::Radians;
        Door.Track(1.f,{.01f*float(Y-Pull.Y),.01f*float(Pull.Z),.01f*float(Pull.X-X)},true,1.f/Hz,
            {float(Side*std::cos(A)),0,float(Side*std::sin(A))});
        auto L=PosadkaDuoPose::State{}.Frame(Clock,Partner,false);
        Door.Look(L);
        float B[27*12]{};
        G.Sample(Clock,0,0,0,0,0,2.f,B,&L.Posture);
        PosadkaFooting::Align(Hero,B,0,0,0);
        Door.Hand(B);
        const auto Wrist=PosadkaReunion::Gesture::Get(B,Side<0?11:7).Point({Side*.1803f,.838f,-.005f});
        if (Frame) Speed=std::max(Speed,double(Hz)*std::sqrt((Wrist+Last*(-1.f)).Size2()));
        Last=Wrist;
        double Gap=100.;
        R::Skin(Body,B,0,[&](size_t V,R::Vec P,R::Vec N,R::Vec)
        {
            const int J=Body.Rest[V].Joint[0];
            assert(P.Valid(300) && std::abs(N.Size2()-1)<.001f);
            const auto Local=Axis.Turn({X+P.X,Y+P.Y,P.Z},-K);
            const double Dist=Side*Local.Y-std::abs(Mark.Y);
            if (J==(Side<0?11:7) || J==(Side<0?12:8) || J==(Side<0?22:21) || J==(Side<0?24:23))
            {
                if (std::abs(Local.X-Mark.X)<7. && std::abs(P.Z-Mark.Z)<2.)
                    Gap=std::min(Gap,Dist);
            }
            else if (Local.X>(Axis.Rear()?-104.:-15.) && Local.X<(Axis.Rear()?-12.:92.) && P.Z>20 && P.Z<136.)
                Sleeve=std::min(Sleeve,Dist);
        });
        Low=std::min(Low,Gap);
        High=std::max(High,Gap);
    }
    std::printf("%d,%s,%d,%d,%.4f,%.4f,%.4f,%.4f\n",Hz,Partner?"utug":"tsarev",I,2*Count+1,Low,High,Sleeve,Speed);
    std::fflush(stdout);
    assert(Low>=0. && High<.4 && High-Low<.01 && Sleeve>1. && Speed<1.);
}
}
int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    PosadkaGait::Library G;
    Load(G,std::filesystem::path(argv[1])/"runtime/hero.gait");
    std::puts("hz,actor,leaf,poses,min_gap_cm,max_gap_cm,body_clearance_cm,wrist_speed_m_s");
    for (bool Partner:{false,true})
    {
        R::Model Hero;
        Load(Hero,std::filesystem::path(argv[Partner?2:1])/(Partner?"runtime/utug.rig":"runtime/hero.rig"));
        assert(PosadkaUtug::IsWitness(Hero)==Partner);
        for (int Hz:{30,60,120}) for (int I=8;I<=11;++I) Measure(G,Hero,Partner,Hz,I);
    }
}
