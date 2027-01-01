// №80. От кресла Антона к проекции. Без смены оси между героями.
#pragma once
#include "PosadkaReelProps.h"
#include "PosadkaSuiteStage.h"
#include "PosadkaBenchHand.h"
#include "PosadkaPassenger.h"

namespace PosadkaReel
{
using PosadkaFirst::Mark;
using PosadkaFirst::Shot;
inline Mark Where(const Take&,bool Friend){return {0.f,Friend ? 66.f:0.f,0.f,0.f};}
inline bool Speaking(const Take& V,bool Friend)
{
    return V.Audible() && V.Say().Actor==(Friend ? Voice::Utug:Voice::Tsarev);
}
inline Shot Camera(const Take& V)
{
    const double K=PosadkaFace::Ramp(LocalTime(V),0.f,3.f);
    const double H=Upstairs(V) ? 37.:0.;
    const auto FaceShot=[&](bool Friend,int Cut)
    {
        const double Y=Friend ? 66.:0.,S=Friend ? -1.:1.;
        return Shot{{95.-6.*K,Y+S*(39.-5.*K),116.+H+6.*K},{13.,Y,121.+H},46.,Cut};
    };
    const auto Front=[&](int Cut)
    {
        return Shot{{162.-14.*K,8.+11.*K,131.+H},{8.,33.,106.+H},54.,Cut};
    };
    switch (V.Now)
    {
    case Phase::Entry:
        if (!V.Part()) return {{-113.+22.*K,2.+9.*K,178.-12.*K},{246.,19.,146.},73.,731};
        if (V.Part()==1) return FaceShot(true,732);
        return {{20.,-35.,89.-K},{20.,-33.,65.},46.,733};
    case Phase::Search:
    {
        const auto D=Place(V,Drive);
        return {{77.-8.*K,-1.+2.*K,25.+23.*Drawer(V)},{D.X+4.,0.,D.Z+.2},46.,734};
    }
    case Phase::Choice:return Front(735);
    case Phase::Source:
        if (!V.Part())
        {
            const auto P=Place(V,Drive);
            return {{P.X-17.,P.Y-3.,P.Z+13.},P,55.,736};
        }
        if (V.Part()==1) return Front(737);
        return {{123.-9.*K,-46.+8.*K,109.+H},{21.,10.,116.+H},55.,738};
    case Phase::Flash:
        if (V.T+.000001<.8) return {{65.,24.,159.},{444.,0.,195.},82.,739};
        if (V.Showing()) return {{112.,0.,194.},{444.,0.,195.},85.,741};
        return {{91.,0.,182.},{444.,0.,195.},83.,V.T<1.2 ? 740:742};
    case Phase::After:
        if (V.Part()==0) return FaceShot(true,743);
        if (V.Part()==1) return FaceShot(false,744);
        if (V.Part()==2 && !Upstairs(V))
            return {{35.+.9*K,0.,56.},{39.2,0.,33.3},43.,745};
        return V.Part()==2 ? FaceShot(true,745):Front(746);
    case Phase::Review:return {{-48.,33.,169.+H},{419.,0.,173.},72.,747};
    default:return Front(735);
    }
}
inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    const float T=float(V.T),A=LocalTime(V),S=Friend ? -1.f:1.f;
    const float Shock=V.Now==Phase::Flash ? Beat(T,.74f+S*.1f,1.27f,2.6f,3.6f):
        V.Now==Phase::After ? Beat(T,-.33f,.48f,.94f,2.6f):0.f;
    const float Look=V.Now==Phase::Entry ? Beat(T,1.46f,2.9f,5.f,6.56f):
        V.Now==Phase::Source ? Beat(T,1.78f,3.34f,4.85f,6.82f):
        V.Now==Phase::After ? Beat(T,1.1f,2.78f,4.57f,5.81f)+Beat(T,7.f,8.42f,10.39f,11.96f):0.f;
    const float Low=V.Now==Phase::Entry ? Beat(T,5.16f,7.31f,9.f,10.f):
        V.Now==Phase::Search || V.Now==Phase::Choice ? 1.f:
        V.Now==Phase::Source ? Beat(T,-1.f,0.f,1.83f,3.3f):
        V.Now==Phase::After ? Beat(T,5.41f,6.36f,7.4f,8.3f):0.f;
    PosadkaFace::Cue F;
    F.Glance=S*(.06f+.92f*Look+.21f*Low)+.03f*std::sin(1.7f*T);
    F.Pitch=.106f-.56f*Low-.09f*Look+.056f*Shock;
    F.Tension=.49f+.43f*Shock+.052f*Low;
    F.Brow=-.28f-.11f*Low+.74f*Shock;
    F.Squint=.14f+.091f*Low+.12f*Shock;
    if (Friend) F.Downturn=.45f+.38f*Shock+.09f*Low;
    if (Speaking(V,Friend))
    {
        PosadkaFace::Say(F,V.Say().Text,A-.055f,2.84f);
        F.Jaw=std::min(F.Jaw,.42f);F.Round*=.46f;
    }
    return F;
}
inline PosadkaPassenger::Mount Grasp(const Take& V,bool Friend,int I)
{
    const auto A=Where(V,Friend);
    const auto P=Place(V,I);
    PosadkaPassenger::Mount H({0,0,0,float(Pitch(V,I)),0,0,0,0});
    H.Centre={float(A.Y-P.Y)*.01f,float(P.Z)*.01f,float(P.X-A.X)*.01f};
    return H;
}
inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    using namespace PosadkaReunion::Gesture;
    const auto F=Face(V,Friend);
    const float T=float(V.T),A=LocalTime(V),Clock=float(std::fmod(V.Clock,2512.));
    const float Lean=V.Now==Phase::Search ? PosadkaFace::Beat(T,0.f,.95f,2.23f,3.58f):0.f;
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    auto& P=Layer.Posture;
    P.Focus=1.f;P.Turn=.85f*F.Glance;P.Pitch=F.Pitch;P.Shoulders=.17f*F.Glance;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    if (!Upstairs(V)) PosadkaSuite::Sit(Bones,Friend);
    PosadkaFirst::Bow(Bones,.065f+(Friend ? .16f:.88f)*Lean);
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    const bool Handle=Raised(V) && Friend==(V.Part()==1);
    for (float Side:{-1.f,1.f})
    {
        if (Filming(V) && !Friend)
        {
            auto H=Grasp(V,false,Phone);
            H.Centre=H.Point(-.154f,0.f,0.f);
            PosadkaPassenger::Grip(H,Bones,Side);
        }
        else if (Handle && Side==(Friend ? 1.f:-1.f))
        {
            auto H=Grasp(V,Friend,Drive);
            H.Centre=H.Point(Friend ? -.016f:.006f,2.45f*Side,0.f);
            PosadkaPassenger::Grip(H,Bones,Side);
        }
        else if (Upstairs(V))
        {
            const float Gesture=Speaking(V,Friend) ? PosadkaFace::Beat(A,.12f,.59f,1.46f,2.58f):0.f;
            Reach(Bones,Side,{Side*.235f,.93f+.28f*Gesture,.153f+.21f*Gesture},
                  {Side*.28f,-.92f+.71f*Gesture,.64f},{1.f,.12f,.1f},.94f,-.51f);
        }
        else
        {
            const float Speak=Speaking(V,Friend) ? PosadkaFace::Beat(A,.28f,.83f,1.14f,2.6f):0.f;
            const Vec Rest{Side*.14f,.705f+.097f*Speak,.37f+.03f*Speak};
            PosadkaBenchHand::Hand(Side>0,Bones,1.f,Rest,A,0.f,0.f);
            if (!Friend && Lean>0.f)
            {
                // В 734 левая кисть у колена, правая касается трубки лотка.
                // Вычитаем наклон груди, чтобы кончик пальца не плыл по ручке.
                const auto Chest=Get(Bones,2);
                const auto Basis=Axes::Read(Chest);
                const auto Local=[&](Vec D){return Vec{Basis.X.Dot(D),Basis.Y.Dot(D),Basis.Z.Dot(D)};};
                const Vec Wrist=Side>0.f ? Vec{.16f,.71f,.42f}:Vec{-.1212f,.4874f,.41823f};
                const Vec Aim=Side>0.f ? Vec{-.32f,-.53f,.91f}:Vec{.49f,-.80f,.4f};
                Reach(Bones,Side,Local(Wrist+Chest.Point({})*(-1)),Local(Aim),
                    Local({1.f,0.f,0.f}),Lean,-.6f);
            }
        }
    }
    Layer.Clock=0.f;Layer.EyeYaw=.21f*F.Glance;Layer.EyePitch=.36f*F.Pitch;
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
