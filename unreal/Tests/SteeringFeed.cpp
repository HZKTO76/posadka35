// SteeringFeed runtime/hero.gait. Накат на ровной дороге и резкая смена курса.
#include "PosadkaGait.h"
#include "PosadkaTransfer.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>

namespace
{
using PosadkaRig::Vec;
using PosadkaTransfer::Get;
using PosadkaTransfer::Feed;
using PosadkaTransfer::Frame;
using PosadkaTransfer::Grip;

struct Pose
{
    Vec Wrist[2];
    float Azimuth[2];
    Pose(const PosadkaGait::Library& Motion,float Angle,bool Utug,const Frame* Target)
    {
        float Bones[324]{};
        Motion.Sample(0,0,0,0,0,0,std::clamp(Angle/.62f,-1.f,1.f),Bones);
        const float Column=Angle*3.2f;
        const auto Sample=[&](const Grip& G)
        {
            for (int I=0;I<2;++I)
            {
                const auto V=G.Hands[I].Out;
                Azimuth[I]=std::atan2(V.Dot(Grip::Up),V.Y)+Column;
                Wrist[I]=Get(Bones,7+4*I).Point({I ? -.1803f:.1803f,.838f,-.005f});
            }
        };
        if (Target)
        {
            const PosadkaTransfer::Pose Change(Bones,Utug,Column,0,0,*Target);
            Sample(Change.Rim);
        }
        else
        {
            const Grip Rim(Bones,Column);
            const PosadkaLever::Reach Arm(Bones,Utug,0);
            Sample(Rim);
        }
    }
};
struct Stats
{
    float Peak=0;
    double Slip=0;
    void Add(const Pose& A,const Pose& B)
    {
        float Best=100;
        for (int I=0;I<2;++I)
        {
            Peak=std::max(Peak,120.f*std::sqrt((B.Wrist[I]+A.Wrist[I]*(-1.f)).Size2()));
            Best=std::min(Best,std::abs(std::remainder(B.Azimuth[I]-A.Azimuth[I],6.28318531f)));
        }
        Slip+=10.*Grip::Radius*Best;
    }
};
void Run(const PosadkaGait::Library& Gait,int Id,bool Utug,double Speed,int Reverse)
{
    PosadkaDrive::State D;
    D.Spec=PosadkaLineup::Cars[Id].Spec;
    D.Vx=Speed/3.6;
    PosadkaDrive::Contact Points[4];
    for (int I=0;I<4;++I)
    {
        const auto Hub=PosadkaLineup::Hub(I,Id);
        Points[I]={.01*Hub.X,.01*Hub.Y,0,true};
    }
    PosadkaDrive::Road Ground(Points,0,0);
    D.HalfTrack=Points[1].Y;
    D.RearHalfTrack=Points[3].Y;
    double Z=0;
    Feed F;
    Stats Before,After;
    Pose Base(Gait,0,Utug,nullptr),Last(Gait,0,Utug,&F.Current);
    PosadkaDrive::Controls Keys;
    double Peak=0;
    for (int T=1;T<=192;++T)
    {
        Keys.Steering=T<=72 ? 1:Reverse;
        D.Advance(Keys,Ground,Z);
        Peak=std::max(Peak,std::abs(3.2*D.Steer));
        const auto Previous=F.Current;
        F.Step(float(3.2*D.Steer),Utug);
        for (int I=0;I<2;++I)
        {
            const auto& H=F.Current.Hands[I];
            assert(std::abs(H.Arc-Previous.Hands[I].Arc)<=.085001f);
            assert(H.Slide>=0 && H.Slide<=1);
        }
        const Pose Old(Gait,float(D.Steer),Utug,nullptr),Now(Gait,float(D.Steer),Utug,&F.Current);
        Before.Add(Base,Old);
        After.Add(Last,Now);
        Base=Old;
        Last=Now;
    }
    const float End=F.Last;
    for (int I=0;I<64;++I) F.Step(End,Utug);
    const Frame Goal(End,Utug);
    for (int I=0;I<2;++I)
    {
        assert(F.Current.Hands[I].Arc==Goal.Hands[I].Arc);
        assert(F.Current.Hands[I].Slide==0);
    }
    std::printf("%d,%s,%.0f,%d,%.2f,%.3f,%.3f,%.2f,%.2f\n",Id,Utug ? "utug":"hero",Speed,Reverse,
        Peak*57.29578,Before.Peak,After.Peak,Before.Slip,After.Slip);
    assert(After.Peak<2.6f && After.Slip<.5*Before.Slip);
}
}
int main(int argc,char** argv)
{
    if (argc!=2) return 2;
    std::ifstream F(argv[1],std::ios::binary);
    const std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(F),{}};
    PosadkaGait::Library Gait;
    if (!Gait.Load(Bytes.data(),Bytes.size())) return 2;
    std::puts("variant,actor,kmh,steering_after_600ms,max_deg,before_m_s,after_m_s,before_slip_mm,after_slip_mm");
    for (int Id:{PosadkaLineup::Torp,PosadkaLineup::Lanos})
        for (bool Utug:{false,true})
            for (int Reverse:{1,0,-1})
                for (double Speed:{20.,30.,40.,50.,60.})
                    Run(Gait,Id,Utug,Speed,Reverse);
}
