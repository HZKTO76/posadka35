// №40. Первая реплика на плане 164. Берём открытые глаза в максимуме поворота.
#include "StarletCast.h"
#include "ProofReview.h"
#include <iostream>

int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    using namespace StarletReview;
    const Cast A(argv[1],argv[2]);
    const auto N=ProofReview::At(1,1.8);
    const auto Shot=PosadkaProof::Camera(N.Proof);
    const auto Mark=PosadkaProof::Where(true);
    const auto F=PosadkaProof::Face(N.Proof,true);
    Bones B{};
    const auto Closed=F.Lids(PosadkaProof::Pose(N.Proof,true,A.Gait,A.Pilot,B.data()));
    assert(Shot.Cut==164 && Mark.Yaw==0 && Closed<.16f && std::abs(F.Glance+.56f)<1.e-5f);
    const auto Head=PosadkaReunion::Gesture::Get(B.data(),4);
    const auto Eyes=Head.Point((A.Pilot.Centers[0]+A.Pilot.Centers[1])*.5f).UE(100);
    const float Frame[]{float(Shot.Eye.X-Mark.X),float(Shot.Eye.Y-Mark.Y),float(Shot.Eye.Z-Mark.Z),
                        float(Shot.Target.X-Mark.X),float(Shot.Target.Y-Mark.Y),float(Shot.Target.Z-Mark.Z),
                        float(Shot.Fov),Eyes.X,Eyes.Y,Eyes.Z};
    std::cout.write(reinterpret_cast<const char*>(Frame),sizeof(Frame));

    // До правки глазные кости получали угол шеи целиком. Повторяем только этот
    // слой со старым коэффициентом, не меняя голову, веки, мимику и саккады.
    auto Before=B;
    auto Old=PosadkaDuoPose::State{}.Frame(float(std::fmod(N.Proof.Clock,1100.)),true,false);
    Old.EyeYaw=F.Glance;
    Old.EyePitch=F.Pitch;
    Old.Gaze(A.Pilot,Before.data(),2.f);
    WardStream(std::cout,A.Pilot,Before,F,Closed,true,false);
    WardStream(std::cout,A.Pilot,B,F,Closed,true,false);
    return !std::cout;
}
