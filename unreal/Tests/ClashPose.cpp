// №92. Запуск ClashPose <PosadkaData> <UtugBake> с моделями героев из игры.
#include "../Source/Posadka35/PosadkaClashPose.h"
#include "../Source/Posadka35/PosadkaClashDrive.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <numbers>
#include <vector>

namespace
{
namespace X=PosadkaClash;
namespace fs=std::filesystem;
using PosadkaRig::Vec;
struct Point { double X,Y,Z; };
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
    using namespace PosadkaReunion::Gesture;
    Span Arm,Leg,Jaw,Eye,Lids,Roof,Soles,Seat,Spine,Handrail,Handle,Foot,Landing;
    Span Offset,Speed,Extremity,Support,Distance,Tube,Jacket,Fold;
    int Frames=0;
    for(int Hz:{30,60,120})
    for(bool Lead:{false,true})
    for(int Retries:{0,1,2})
    {
        X::Take V{};
        V.Live=true;
        V.Game.FirstUtug=Lead;
        V.Game.Answered=Retries!=2;
        V.Game.Starlet=Retries==2;
        Point Last[2][7]{};
        int Jams=0;
        for(int I=0;I<28*Hz;++I)
        {
            if(V.Transfer()) V.Switch(!Lead);
            const auto Phase=V.Game.Now;
            Point Shoulder[2]{},Free[2]{};
            const bool Catch=Retries==1 && Hz==60 && V.GripAge()>.28 && V.GripAge()<.43;
            std::vector<Point> Coat,Hand;
            for(bool Friend:{false,true})
            {
                const auto M=X::Where(V,Friend);
                const X::Acting::Move A(V,Friend);
                const auto F=X::Face(V,Friend);
                float B[27*12]{};
                Lids.Add(X::Pose(V,Friend,Gait,Rig[Friend],B));
                Jaw.Add(F.Jaw);
                Eye.Add(F.Glance);
                ++Frames;
                for(float C:B) assert(std::isfinite(C));
                const auto Track=[&](int J,Vec Bone)
                {
                    const auto P=World(M,Bone);
                    auto& Q=Last[Friend][J];
                    if(I) (J==0 ? Speed:Extremity).Add(Hz*std::hypot(P.X-Q.X,P.Y-Q.Y,P.Z-Q.Z));
                    Q=P;
                };
                Track(0,Get(B,0).Point({0,.94f,0}));
                for(int N:{5,9})
                {
                    const float S=N==5 ? 1.f:-1.f;
                    const auto U=Get(B,N).Point({S*.1803f,1.383f,-.005f});
                    const auto E=Get(B,N+1).Point({S*.1803f,1.093f,-.005f});
                    const auto W=Get(B,N+2).Point({S*.1803f,.838f,-.005f});
                    Arm.Add(std::sqrt((U+E*(-1)).Size2())-.29);
                    Arm.Add(std::sqrt((W+E*(-1)).Size2())-.255);
                    const auto Palm=Get(B,N+2).Point({S*.1803f,.7805f,-.005f});
                    if (S!=A.S)
                    {
                        Free[Friend]=World(M,Palm);
                        Shoulder[Friend]=World(M,U);
                    }
                    const int K=N+8;
                    const auto Hip=Get(B,K).Point({S*.095f,.94f,0});
                    const auto Knee=Get(B,K+1).Point({S*.095f,.5f,0});
                    const auto Ankle=Get(B,K+2).Point({S*.095f,.08f,0});
                    Leg.Add(std::sqrt((Hip+Knee*(-1)).Size2())-.44);
                    Leg.Add(std::sqrt((Ankle+Knee*(-1)).Size2())-.42);
                    const int First=N==5 ? 1:4;
                    Track(First,E);Track(First+1,Palm);Track(First+2,Ankle);
                }
                if (Phase==X::Phase::Done)
                {
                    assert(M.X<-360. && M.Y*A.S>75. && M.Z==0.);
                    const auto Van=X::Drive::Van(V.ImpactAge()),Car=X::Drive::Patrol(V.ImpactAge());
                    const double Target=std::atan2(Car.Y-Van.Y-M.Y,Car.X-Van.X-M.X)*180./Pi;
                    assert(std::abs(std::remainder(M.Yaw-Target,360.))<.6);
                    continue;
                }
                // Зазоры до обивки и металла измеряем на деформированных вершинах.
                if (Catch)
                {
                    for(const auto& U:Rig[Friend].Parts[PosadkaRig::Body].Rest)
                    {
                        const int K=U.Joint[0];
                        const auto P=World(M,PosadkaRig::Bone(B,U).Point(U.P));
                        if(P.Z<130 || P.Z>170 || P.X < -135 || P.X > -92) continue;
                        if(A.First) Coat.push_back(P);
                        else if(K==7 || K==8 || K==11 || K==12 || K>=21) Hand.push_back(P);
                    }
                }
                if (Retries || Hz!=60 || I%6 || (V.Clock>.5 && V.Clock<5.2)) continue;
                Span Floor,Pad,Grip,Lever,Shoe,Tip;
                for (int J:{PosadkaRig::Body,PosadkaRig::Hair,PosadkaRig::Face})
                for (const auto& U:Rig[Friend].Parts[J].Rest)
                {
                    const auto P=World(M,PosadkaRig::Bone(B,U).Point(U.P));
                    const int K=U.Joint[0];
                    if (P.X>-224.) Roof.Add(P.Z);
                    Floor.Add(P.Z-(P.X>-214. ? 62.:P.X>-224. ? 49.:P.X>-245. ? 31.:0.));
                    if (A.Stand<0. && P.Z>90. && P.Z<122. && P.Y*A.S>44. && P.X>-161.) Pad.Add(P.Z-106.);
                    if (P.Z>108. && P.Z<153. && P.X>-165.) Spine.Add(P.Y*A.S);
                    if (P.Z>112. && P.Z<153.) Tube.Add(std::hypot(P.X+169.,P.Y-46.*A.S)-1.3);
                    const bool Outside=Friend ? (K==7 || K==8 || K==21 || K==23):(K==11 || K==12 || K==22 || K==24);
                    if (Outside && std::abs(P.Z-132.)<18.) Grip.Add(std::hypot(P.X+169.,P.Y-46.*A.S)-1.3);
                    if (K==(Friend ? 21:22)) Tip.Add(std::hypot(P.X+169.,P.Y-46.*A.S)-1.3);
                    if (Outside && std::abs(P.Z-123.)<13.) Lever.Add(std::hypot(P.X+204.,P.Y-14.)-1.35);
                    if (K==19 || K==20) Shoe.Add(P.X+209.3);
                }
                if (A.Stand<0.) Seat.Add(Pad.Lo);
                if (A.First && V.GripAge()>.25 && V.ImpactAge()>.51 && A.Stand<-.2) Fold.Add(Tip.Lo);
                if (V.ImpactAge()>.36 && A.Stand<0.) Handrail.Add(Grip.Lo);
                if (A.Stand>1.1 && Phase==X::Phase::Pull && !A.First)
                {
                    if (Friend) Handle.Add(Lever.Lo);
                    else Foot.Add(Shoe.Lo);
                }
                if (A.Walk>=0. && A.Walk<2.8) Landing.Add(Floor.Lo);
                else if (A.Stand<=0. || A.Stand>1.) Soles.Add(Floor.Lo);
                Offset.Add(Floor.Lo);
            }
            if(Catch)
            {
                Span Gap;
                for(auto U:Hand) for(auto C:Coat)
                    Gap.Add(std::hypot(C.X-U.X,C.Y-U.Y,C.Z-U.Z));
                Jacket.Add(Gap.Lo);
            }
            const auto& P=Last[0][0];
            const auto& Q=Last[1][0];
            Distance.Add(std::hypot(P.X-Q.X,P.Y-Q.Y,P.Z-Q.Z));
            if (!V.Game.Caught && V.GripAge()>.28 && V.GripAge()<.43 && V.ImpactAge()>.28)
            {
                const auto& R=Shoulder[Lead];
                const auto& W=Free[!Lead];
                Support.Add(std::hypot(R.X-W.X,R.Y-W.Y,R.Z-W.Z));
            }
            if(Phase==X::Phase::Done) break;
            const bool Hit=V.Game.Window() && V.Game.T>V.Game.Start()+.1;
            const bool Brace=Phase==X::Phase::Brace && (Retries==0 ? Hit:Retries==2 && V.Game.T>.7);
            const bool Pull=Phase==X::Phase::Pull && (Jams==Retries ? Hit:V.Game.T>.91);
            V.Advance(1./Hz,Brace || Pull);
            if (Phase==X::Phase::Pull && V.Game.Now==X::Phase::Jam) ++Jams;
        }
        assert(V.Game.Now==X::Phase::Done && V.Game.Caught==(Retries==0) && Jams==Retries);
    }
    assert(Arm.Within(-.00001,.00001) && Leg.Within(-.00001,.00001));
    assert(Jaw.Within(0.,1.) && Jaw.Hi-Jaw.Lo>.2);
    assert(Eye.Within(-1.,1.) && Eye.Hi-Eye.Lo>1.);
    assert(Lids.Within(0.,1.) && Lids.Hi>.99 && Lids.Lo<.01);
    assert(Roof.Within(61.,206.) && Spine.Within(-76.,79.));
    assert(Seat.Within(-.9,.9) && Soles.Within(-.5,.75));
    assert(Offset.Within(-.5,4.5) && Landing.Within(-.5,4.5));
    assert(Fold.Within(.05,.4));
    assert(Handrail.Within(0.,.45) && Tube.Lo>=0.);
    assert(Handle.Within(0.,.4) && Foot.Within(0.,1.));
    assert(Support.Within(8.,14.) && Jacket.Within(0.,.5));
    assert(Distance.Lo>55. && Speed.Within(0.,260.) && Extremity.Within(0.,650.));
    std::printf("ClashPose %d poses 30/60/120 Hz, peak %.2f cm/s, roof %.2f cm, soles %.2f..%.2f cm\n",
        Frames,Extremity.Hi,Roof.Hi,Offset.Lo,Offset.Hi);
    std::printf("Gaps (mm) rail %.2f..%.2f, fingers %.2f..%.2f, handle %.2f, toe %.2f, jacket %.2f..%.2f\n",
        10.*Handrail.Lo,10.*Handrail.Hi,10.*Fold.Lo,10.*Fold.Hi,
        10.*Handle.Hi,10.*Foot.Hi,10.*Jacket.Lo,10.*Jacket.Hi);
}
