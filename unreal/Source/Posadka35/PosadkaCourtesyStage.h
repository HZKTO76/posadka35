// №55 «Вежливые люди». При выстреле взгляд уходит к сторожу.
// Кадры 329–339, см UE. Кости и двухзвенная опора руки в метрах P35H.
#pragma once
#include "PosadkaCourtesyHand.h"
#include "PosadkaFirstPose.h"
#include "PosadkaBenchHand.h"

namespace PosadkaCourtesy
{
using PosadkaFirst::Mark;
using PosadkaFirst::Shot;
inline Mark Where(const Take&,bool Friend){return {0.f,Friend ? 40.f:-45.f,0.f,0.f};}
inline float LocalTime(const Take& V){return float(std::clamp(V.T-2.*V.Part(),0.,2.));}

inline Shot Camera(const Take& V)
{
    using PosadkaFace::Ramp;
    const float T=float(V.T);
    const double U=Ramp(LocalTime(V),0.f,2.f);
    const int I=V.Part();
    const auto Close=[&](bool Friend)
    {
        const double S=Friend ? 1.:-1.;
        return Shot{{91.-8.*U,-11.*S,159.+3.*U},{11.,S*41.,163.5},49.,Friend ? 331:330};
    };
    const auto Floor=[](double K)
    {
        return Shot{{98.,40.+4.*K,65.+8.*K},{23.,39.,161.-7.*K},58.,334};
    };
    const auto Two=[](double Z)
    {
        return Shot{{134.,-14.,Z},{5.,-2.,145.},75.,339};
    };
    const auto Hands=[&]()
    {
        const auto P=Hand::Wrist(V);
        return Shot{{P.X+24.,P.Y+50.,P.Z+29.},{P.X+15.,P.Y,P.Z+4.},48.,336};
    };
    switch (V.Now)
    {
    case Phase::Entry:
        if (!I) return {{132.-18.*U,33.-26.*U,185.-14.*U},{1.,0.,147.},77.,329};
        return Close(I==2);
    case Phase::Blackout:
        if (V.T<2.)
        {
            // Короткий удар о ступень и второй толчок головы при приземлении.
            const double Drop=Ramp(T,.68f,1.23f),Bounce=PosadkaFace::Beat(T,1.23f,1.33f,1.34f,1.49f);
            return {{118.-20.*Drop,16.+24.*Drop,167.-102.*Drop+4.*Bounce},
                    {6.+13.*Drop,-5.+44.*Drop,149.+11.*Drop+14.*std::sin(Drop*3.14)-9.*Bounce},75.-13.*Drop,332};
        }
        return {{117.,94.-32.*U,125.+9.*U},{10.,-42.+84.*U,160.-3.*U},61.,333};
    case Phase::Switch:return Floor(0.);
    case Phase::Listen:return Floor(Ramp(T,0.f,4.f));
    case Phase::Choose:return {{114.,87.,83.},{20.,14.,143.},73.,335};
    case Phase::Grip:case Phase::Slip:return Hands();
    case Phase::Help:
        if (V.T<1.) return Hands();
        if (V.T<2.97)
        {
            const double H=Hand::Lift(V);
            return {{98.,43.,65.+98.*H},{33.-23.*H,40.,148.+14.*H},61.,337};
        }
        if (V.T<4.) return Close(true);
        if (V.T<6.) return Close(false);
        return Two(163.);
    case Phase::Leave:
        if (!I) return {{97.,40.,65.},{20.,37.-16.*U,152.},68.,338};
        if (I==1) return Two(102.);
        return Close(I==3);
    default:return Two(V.Pick==2 ? 87.:163.);
    }
}

inline float Bowing(const Take& V)
{
    using PosadkaFace::Ramp;
    const float T=float(V.T);
    switch (V.Now)
    {
    case Phase::Blackout:return Ramp(T,.7f,1.62f);
    case Phase::Switch:case Phase::Listen:case Phase::Choose:case Phase::Grip:case Phase::Slip:return 1.f;
    case Phase::Help:return 1.f-Hand::Lift(V);
    case Phase::Leave:return 1.f-Ramp(T,0.f,.73f);
    default:return 0.f;
    }
}

namespace Landing
{
using PosadkaRig::Vec;
struct Aim
{
    float Turn,Pitch;
    Vec Point;
};

inline Aim Focus(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    using PosadkaFace::Ramp;
    const float S=Friend ? -1.f:1.f,D=float(V.T);
    const Aim Partner{S*1.03f,-.005f,
        {Friend ? 5.5f:6.5f,Where(V,!Friend).Y*.76f,Friend ? 165.3f:164.4f}};
    const Aim Anton{Friend ? -.04f:.32f,-.06f,{169.f,28.f,160.f}};
    const Aim Standing{Friend ? .01f:.40f,-.09f,{98,43,163}};
    const Aim Fallen{Friend ? .01f:.49f,Friend ? -.39f:-.43f,{98,40,65}};
    const float Lift=Hand::Lift(V);
    const Aim Palm{Friend ? -.31f:.61f,Friend ? -.58f:-.40f,{59,24,97.79f}};
    Aim A=Anton;
    const auto Look=[&](const Aim& To,float W)
    {
        // Глаза выходят к цели чуть раньше головы. Вектор сходится на
        // руке, на глазах сторожа и на лице друга в разных планах.
        A.Turn+=(To.Turn-A.Turn)*W;
        A.Pitch+=(To.Pitch-A.Pitch)*W;
        A.Point=A.Point+(To.Point+A.Point*(-1))*(W+.56f*W*(1.f-W));
    };
    switch (V.Now)
    {
    case Phase::Entry:
        Look(Partner,Beat(D,Friend ? 2.14f:2.32f,Friend ? 3.02f:3.24f,3.98f,4.90f));
        break;
    case Phase::Blackout:
        Look(Fallen,Ramp(D,.72f,1.68f));
        break;
    case Phase::Switch:A=Fallen;break;
    case Phase::Listen:
    {
        A=Fallen;
        const auto P=Camera(V).Eye;
        A.Point={float(P.X),float(P.Y),float(P.Z)};
        Look(Palm,Ramp(D,3.21f,3.99f));
        break;
    }
    case Phase::Grip:case Phase::Slip:case Phase::Choose:A=Palm;break;
    case Phase::Help:
        A=Palm;
        Look(Fallen,Ramp(D,.12f,.83f));
        Look(Standing,Lift);
        Look(Partner,Beat(D,Friend ? 2.82f:3.03f,3.79f,4.50f,5.47f));
        break;
    case Phase::Leave:
        A=Palm;
        Look(Anton,Ramp(D,0.f,.88f));
        Look(Fallen,Beat(D,2.03f,2.77f,3.07f,4.10f));
        Look(Partner,Beat(D,3.30f,4.32f,6.19f,7.67f));
        break;
    case Phase::Review:if (V.Pick==1) A=Standing;break;
    default:break;
    }
    return A;
}

inline void Watch(const Take& V,bool Friend,const PosadkaRig::Model& Rig,float* Bones)
{
    using namespace PosadkaReunion::Gesture;
    const auto Local=PosadkaFirst::Local(Where(V,Friend),Focus(V,Friend).Point);
    const auto Head=Get(Bones,4);
    const auto A=Axes::Read(Head);
    for (int I=0;I<2;++I)
    {
        const Vec C=Rig.Centers[I],D=Local+Head.Point(C)*(-1);
        const float X=D.Dot(A.X),Y=D.Dot(A.Y),Z=D.Dot(A.Z);
        const float Yaw=std::clamp(std::atan2(X,Z),-.41f,.41f);
        const float Pitch=std::clamp(std::atan2(Y,std::hypot(X,Z)),-.39f,.30f);
        const float Cy=std::cos(Yaw),Sy=std::sin(Yaw),Cp=std::cos(Pitch),Sp=std::sin(Pitch);
        Axes{{Cy,0,-Sy},{-Sy*Sp,Cp,-Cy*Sp},{Sy*Cp,Sp,Cy*Cp}}.Put(Bones,25+I,C,C);
    }
}
}

inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    const float T=LocalTime(V),D=float(V.T);
    const bool Talk=V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev);
    const float W=Beat(T,.02f,.41f,1.33f,1.97f);
    const float K=Bowing(V);
    const float Shock=V.Now==Phase::Blackout ? Beat(D,.68f,.78f,1.01f,1.66f):
        V.Now==Phase::Slip ? Beat(D,.02f,.21f,.53f,1.18f):0.f;
    const float Pull=V.Now==Phase::Help ? Beat(D,0.f,.37f,1.47f,2.37f):0.f;
    const float Lost=V.Now==Phase::Leave ? Beat(D,.11f,.74f,3.15f,4.02f):0.f;
    PosadkaFace::Cue F;
    const auto Target=Landing::Focus(V,Friend);
    F.Glance=Target.Turn;
    F.Pitch=Target.Pitch-.105f*Shock;
    F.Brow=(Talk ? .21f:-.09f)*W-.27f*K-.45f*Shock-.44f*Pull;
    F.Squint=.08f*K+.82f*Shock+.26f*Pull;
    F.Tension=.22f*K+.12f*W+.45f*Shock+.41f*Pull+.23f*Lost;
    // Сторож говорит о выстреле Антона. Если Утюг прошёл мимо,
    // реакция возникает позже, когда его останавливает Царёв.
    const float Doubt=V.Now==Phase::Help ? Beat(D,2.68f,3.39f,4.41f,5.86f):
        V.Now==Phase::Leave ? Beat(D,4.13f,4.95f,5.73f,7.84f):0.f;
    F.Brow+=(V.Now==Phase::Help ? .48f:-.43f)*Doubt;
    F.Tension+=(Friend ? .52f:.38f)*Doubt;
    F.Downturn=(Friend ? .38f:.28f)*Doubt+.24f*Lost+.18f*K;
    F.Squint+=.19f*Doubt;
    if (Talk)
    {
        F.Pitch-=.07f*Beat(T,.25f,.51f,.66f,.99f);
        PosadkaFace::Say(F,V.Line(),T-.04f,1.86f);
    }
    return F;
}

inline void Support(const Take& V,float* B,float Speak)
{
    using namespace PosadkaReunion::Gesture;
    const float K=Hand::Reach(V);
    const auto P=Hand::Wrist(V);
    const Vec Wrist{.1803f,.838f,-.005f},Elbow{.1803f,1.093f,-.005f},Shoulder{.1803f,1.383f,-.005f};
    const Vec Hold{.18f,float(P.Z*.01),float(P.X*.01)};
    const Vec Rest{.226f-.056f*Speak,1.04f+.18f*Speak,.29f+.072f*Speak};
    const Vec Base=Get(B,2).Point(Shoulder);
    const Vec To=Rest*(1-K)+Hold*K+Base*(-1),Axis=To.Unit(),Pole{.52f,-1.f,-.36f};
    const Vec Bend=(Pole+Axis*(-Pole.Dot(Axis))).Unit();
    const float D=std::clamp(std::sqrt(To.Size2()),.0351f,.5449f);
    const float Along=(D*D+.29f*.29f-.255f*.255f)/(2.f*D);
    const Vec Upper=Axis*Along+Bend*std::sqrt(.29f*.29f-Along*Along);
    const Vec Lower=Axis*D+Upper*(-1),Hinge=Cross(Lower,Upper).Unit();
    const auto Palm=Axes::Aim({0,0,1},{0,-1,0}).BlendFrom(Axes::Aim({.14f,.1f,.81f},{1,-.42f,0}),K);
    const auto Arm=Axes::Aim(Upper,Hinge).Put(B,5,Shoulder,Base);
    const auto Fore=Axes::Aim(Lower,Hinge*.42f+Palm.X*.58f).Put(B,6,Elbow,Arm.Point(Elbow));
    const auto PalmBone=Palm.Put(B,7,Wrist,Fore.Point(Wrist));
    const Vec Knuckle{.1783f,.723f,-.0027f},End{.1673f,.6914f,-.0081f},Thumb{.1463f,.7826f,.0413f};
    const auto Mid=Palm.Put(B,8,Knuckle,PalmBone.Point(Knuckle));
    Palm.Put(B,21,End,Mid.Point(End));
    Palm.Put(B,23,Thumb,PalmBone.Point(Thumb));
}
inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    const float Clock=float(std::fmod(V.Clock,2512.));
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    const auto F=Face(V,Friend);
    const float K=Bowing(V);
    auto& P=Layer.Posture;
    P.Focus=1.f;P.Turn=F.Glance;P.Shoulders=F.Glance*(.36f-.31f*Hand::Reach(V));
    P.Pitch=F.Pitch;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFirst::Bow(Bones,.028f+(Friend ? .44f:.136f)*K);
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    const float T=LocalTime(V);
    const bool Talk=V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev);
    const float Speak=Talk ? PosadkaFace::Beat(T,.02f,.49f,.9f,1.81f):0.f;
    if (Friend) Support(V,Bones,Speak);
    else PosadkaBenchHand::Hand(false,Bones,0.f,{},T,Speak,K*.71f);
    Landing::Watch(V,Friend,Rig,Bones);
    return Layer.Closed;
}
}
