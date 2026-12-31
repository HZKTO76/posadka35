// №74. Антон сидит справа вне кадра. Камера на левом кресле и на крыле.
// Тот же крен, который корректирует игрок, проходит через окна и авиагоризонт.
#pragma once
#include "PosadkaBackwaterProps.h"
#include "PosadkaSuiteStage.h"

namespace PosadkaBackwater
{
using PosadkaFirst::Mark;
using PosadkaFirst::Shot;
inline Mark Where(bool Friend){return {0.f,0.f,Friend ? 0.f:-30.f,0.f};}
inline Shot Camera(const Take& V)
{
    using PosadkaFace::Ramp;
    const double U=Ramp(LocalTime(V),0.f,2.4f),T=V.T;
    const int I=V.Part();
    const auto Portrait=[&](){return Shot{{67.-4.*U,48.,129.},{21.,0.,124.},73.,633};};
    const auto Passenger=[&](){return Shot{{55.,94.-6.*U,122.},{20.,0.,116.},74.,645};};
    const auto Flight=[&](int Cut,double Y){return Shot{{32.,Y,138.},{197.,Y-5.,116.},85.,Cut};};
    switch (V.Now)
    {
    case Phase::Entry:
        if (!I) return {{15.+9.*U,25.,139.},{125.,7.,123.},84.,632};
        if (I==1) return Portrait();
        return {{19.+4.*U,29.,113.},{64.,32.,91.},59.,634};
    case Phase::Course:return Flight(635,0.);
    case Phase::Turn:
    {
        const double S=V.Side==1 ? -1.:1.;
        return {{32.,0.,137.},{157.,S*40.*U,121.},84.,V.Side==1 ? 636:637};
    }
    case Phase::Approach:
        if (!I) return Portrait();
        return {{36.+2.*U,0.,128.},{53.,0.,90.},85.,638};
    case Phase::Level:return {{36.,0.,105.},{61.,0.,92.},72.,639};
    case Phase::Final:return {{56.-17.*U,-63.,143.},{-31.,-234.,-34.},75.,640};
    case Phase::Brace:return {{47.,9.,102.},{26.,1.,76.},51.,641};
    case Phase::Splash:
        if (T<.64) return {{42.,-59.,131.+5.*Punch(V)},{-50.,-268.,34.},74.,642};
        if (T<1.38) return {{-94.,-107.,116.+7.*Punch(V)},{16.,-177.,52.},81.,643};
        if (T<2.4) return {{54.,78.,128.-11.*Punch(V)},{24.,0.,119.-10.*Punch(V)},76.,644};
        return Passenger();
    case Phase::After:
        if (!I) return {{20.+6.*U,33.,112.},{64.,32.,91.},64.,634};
        if (I==1) return {{51.,92.-4.*U,121.},{20.,3.,116.},75.,646};
        if (I==2) return Passenger();
        return Portrait();
    default:
    {
        const double Retreat=Ramp(float(T),0.f,4.f);
        return {{39.-12.*Retreat,82.+10.*Retreat,127.},{21.,0.,116.},74.,647};
    }
    }
}

inline bool Speaking(const Take& V){return V.Audible() && V.Say().Actor==Voice::Utug;}
inline float Hurt(const Take& V)
{
    return V.Pick==2 ? PosadkaFace::Ramp(float(SeaTime(V)),1.4f,2.49f):0.f;
}
inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    PosadkaFace::Cue F;
    if (!Friend) return F;
    using PosadkaFace::Beat;
    using PosadkaFace::Ramp;
    const float T=LocalTime(V),D=float(V.T),A=float(SeaTime(V));
    const float Look=V.Side==1 ? -1.f:1.f;
    const float HurtArm=Hurt(V),Crush=float(Punch(V));
    const float Tuck=Beat(A,-1.91f,-1.11f,1.92f,4.51f);
    const float Awake=Beat(A,1.42f,2.89f,5.05f,5.73f);
    const float Word=Speaking(V) ? Beat(T,.06f,.38f,1.43f,2.29f):0.f;
    float Pitch=-.1f,Yaw=0.f;
    if (V.Now==Phase::Entry)
    {
        Yaw=.85f*Beat(D,.41f,.96f,3.31f,4.16f)+(V.Mechanic ? -.61f:.61f)*Beat(D,4.73f,5.42f,6.44f,7.15f);
        Pitch-=.38f*Beat(D,3.44f,3.96f,4.37f,5.37f);
    }
    if (V.Now==Phase::Turn) Yaw=Look*.86f*Beat(D,.01f,.61f,1.97f,2.4f);
    if (V.Now==Phase::Approach)
    {
        Yaw=Look*.56f*Beat(D,.05f,.47f,1.46f,2.17f);
        Pitch-=.47f*Ramp(D,2.4f,3.37f);
    }
    if (V.Now==Phase::Level) Pitch=-.57f;
    if (V.Now==Phase::Final) Pitch-=.47f*(1.f-Ramp(D,.02f,.51f));
    if (V.Now==Phase::After || V.Now==Phase::Review)
    {
        Yaw=.79f*Beat(A,5.11f,5.89f,7.29f,8.07f)+.41f*Beat(A,10.47f,11.14f,12.46f,13.29f);
        Pitch-=.51f*HurtArm*Beat(A,7.22f,7.98f,8.76f,9.68f)+.18f*Ramp(A,12.35f,14.23f);
    }
    F.Glance=Yaw+.24f*Awake;
    F.Pitch=Pitch-.42f*Tuck-.26f*Awake-.12f*HurtArm-.08f*Word;
    F.Tension=std::min(1.f,.68f+.35f*Word+.25f*HurtArm+.46f*Tuck+.44f*Crush);
    F.Brow=std::clamp(-.37f-.53f*Word-.43f*Tuck+.63f*Awake-.27f*HurtArm,-1.f,1.f);
    F.Squint=std::min(1.f,.08f+.12f*Word+.24f*HurtArm+.39f*Tuck+.42f*Crush+
        Beat(A,.6f,.71f,1.73f,2.36f)+.55f*Beat(A,3.19f,3.37f,3.59f,4.37f));
    if (Speaking(V))
    {
        PosadkaFace::Say(F,V.Say().Text,T-.04f,2.3f);
        if (F.Round<0.f) F.Round*=.12f;
        F.Round+=.29f*Word;
        F.Jaw=std::max(F.Jaw,.19f*Word);
    }
    return F;
}

inline Site Grip(const Take& V,bool Left)
{
    const auto P=Place(V,Wheel);
    const double Angle=Pitch(V,Wheel)*.017453292519943295;
    const double C=std::cos(Angle),S=std::sin(Angle),Y=Left ? -14.:14.;
    return {P.X,P.Y+Y*C-7.5*S,P.Z+Y*S+7.5*C};
}
inline Site Catch(const Take& V)
{
    const auto P=Place(V,Clasp);
    return {P.X,P.Y,P.Z+1.2};
}
inline float OnBelt(const Take& V)
{
    return PosadkaFace::Beat(float(SeaTime(V)),-2.02f,-1.37f,1.83f,3.46f);
}

inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones || !Friend) return 0.f;
    using PosadkaFace::Beat;
    using PosadkaFace::Ramp;
    const float Clock=float(std::fmod(V.Clock,2512.)),A=float(SeaTime(V));
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,true,false);
    const auto F=Face(V,true);
    auto& P=Layer.Posture;
    P.Focus=1.f;P.Turn=.83f*F.Glance;P.Shoulders=.087f*F.Glance;
    P.Pitch=F.Pitch+.23f*float(Punch(V));
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaSuite::Sit(Bones,true);
    PosadkaFirst::Bow(Bones,.061f-.074f*F.Pitch-.01745329f*float(BeltAngle(V))+.052f*Hurt(V));
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    for (bool Left:{true,false})
    {
        // Правой рукой утягивает замок. После промаха поддерживает
        // правое плечо левой рукой, сохраняя опору в кресле.
        const auto A1=Grip(V,Left),A2=Catch(V);
        const float K=Left ? 0.f:OnBelt(V);
        const float Loose=Ramp(A,1.83f,3.46f)*(Left ? 0.f:1.f);
        const auto Blend=[&](double X,double Y,double Z){return float((X*(1.-K-Loose)+Y*K+Z*Loose)*.01);};
        PosadkaRig::Vec Goal{Blend(-A1.Y,-A2.Y,Left ? 13.: -13.),
            Blend(A1.Z,A2.Z,73.)+.29f*K*(1.f-K-Loose),Blend(A1.X,A2.X,32.)};
        if (!Left && V.Pick==2) Goal.Y+=.033f*float(Punch(V));
        PosadkaBenchHand::Hand(Left,Bones,1.f,Goal,LocalTime(V),0.f,0.f);
        if (!Left && K>0.f)
        {
            // Обходим правую лямку тыльной стороной кисти. Перед вторым
            // решением локтя переносим запястье по дуге вокруг пальца.
            using namespace PosadkaReunion::Gesture;
            const Vec Wrist{-.1803f,.838f,-.005f};
            const float S=std::sin(2.08f*K),C=std::cos(2.08f*K);
            const auto Twist=[&](Vec Q){return Vec{C*Q.X+S*Q.Z,Q.Y,C*Q.Z-S*Q.X};};
            const auto D=Get(Bones,11).Point(Wrist)+Goal*(-1);
            PosadkaBenchHand::Hand(false,Bones,1.f,Goal+Twist(D)+D*(-1),LocalTime(V),0.f,0.f);
            for (int I:{11,12,22,24})
            {
                const auto Palm=Get(Bones,I);
                const auto U=Axes::Read(Palm);
                Axes{Twist(U.X),Twist(U.Y),Twist(U.Z)}.Put(Bones,I,Wrist,Palm.Point(Wrist));
            }
        }
        if (Left)
        {
            const float Hold=Hurt(V)*Beat(A,2.29f,3.75f,8.98f,11.33f);
            if (Hold>0.f) PosadkaReunion::Gesture::Reach(Bones,1.f,{-.087f,1.345f,.18f},
                {-.87f,-.43f,-.27f},{.21f,-.22f,.89f},Hold,-.59f);
        }
    }
    Layer.Clock=0.f;
    Layer.EyeYaw=std::clamp(.41f*F.Glance,-.25f,.25f);
    Layer.EyePitch=.38f*F.Pitch;
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
