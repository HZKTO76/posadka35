// Общая двухзвенная цепь P35G для опоры и постановочных поз.
#pragma once
#include "PosadkaReunionPose.h"

namespace PosadkaLeg
{
using namespace PosadkaReunion::Gesture;
inline void Leg(float* B,int J,Vec Foot,Axes Boot,Vec Pole)
{
    const int K=13+4*J;
    const float S=J ? -1.f:1.f;
    const Vec Base{.095f*S,.94f,0},Knee{Base.X,.50f,0},Ankle{Base.X,.08f,0};
    const auto Start=Get(B,0).Point(Base);
    const auto Delta=Foot+Start*(-1);
    const auto Axis=Delta.Unit();
    const auto Bend=(Pole+Axis*(-Axis.Dot(Pole))).Unit();
    const float D=std::clamp(std::sqrt(Delta.Size2()),.1f,.859f);
    const float Length=(D*D+.44f*.44f-.42f*.42f)/(2.f*D);
    const auto Upper=Axis*Length+Bend*std::sqrt(std::max(0.f,.44f*.44f-Length*Length));
    const auto Lower=Axis*D+Upper*(-1);
    const auto Hinge=Cross(Upper,Lower).Unit();
    const auto H=Axes::Aim(Upper,Hinge).Put(B,K,Base,Start);
    const auto L=Axes::Aim(Lower,Hinge).Put(B,K+1,Knee,H.Point(Knee));
    Boot.Put(B,K+2,Ankle,L.Point(Ankle));
    std::memcpy(B+12*(K+3),B+12*(K+2),12*sizeof(float));
}
}
