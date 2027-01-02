// №87. На тренировочной площадке Утюг один. Голоса друзей идут по громкой связи.
#pragma once
#include "PosadkaRoccoRun.h"
#include "PosadkaRoccoPaws.h"
#include "PosadkaStepsPose.h"
#include "PosadkaPassenger.h"
#include "PosadkaFirstCamera.h"

namespace PosadkaRocco
{
using PosadkaFirst::Mark;
using PosadkaFirst::Point;
using PosadkaFirst::Shot;
inline constexpr int DogBase=4,Total=DogBase+Dog::Count;
inline bool Visible(const Take&,int I){return I>=0 && I<Total;}
inline Mark Where(const Take&,bool){return {0.f,0.f,0.f,0.f};}
inline float Ease(double T,float A,float B){return PosadkaFace::Ramp(float(T),A,B);}
inline float SlotTime(const Take& V){return float(std::clamp(V.T-Seconds*V.Part(),0.,Seconds));}
inline bool Leaving(const Take& V){return !V.Matched || V.Pair();}
inline double Since(const Take& V){return V.Ready() ? 12.:V.Now==Phase::After ? V.T:0.;}
inline float Flare(const Take& V)
{
    if (V.Now!=Phase::Listen) return 0.f;
    float A=0.f;
    for (float Start:{.2f,1.28f,4.8f})
        A+=PosadkaFace::Beat(float(V.T)-Start,-.09f,-.03f,.02f,.29f);
    return A;
}
inline float Startle(double Time,bool Matched)
{
    using PosadkaFace::Beat;
    const float T=float(Time);
    return .18f+.51f*Beat(T,.24f,.39f,.57f,1.09f)+.82f*Beat(T,1.31f,1.55f,1.68f,2.29f)
        +(Matched ? .22f:.78f)*Beat(T,4.84f,5.01f,5.34f,6.57f);
}
inline float RetryWeight(const Take& V)
{
    return V.RetryAt>=0. && V.Now==Phase::Listen ? 1.f-Ease(V.T,0.f,.24f):0.f;
}
inline float Fear(const Take& V)
{
    using PosadkaFace::Beat;
    if (V.Now==Phase::Listen)
    {
        const float F=Startle(V.T,V.Matched);
        return F+RetryWeight(V)*(Startle(V.RetryAt,false)-F);
    }
    if (V.Now>=Phase::After)
    {
        const float Z=V.Matched ? .22f:.78f;
        return .18f*(1.f-Ease(Since(V),0.f,1.5f))+Z*Beat(float(6.+Since(V)),4.84f,5.01f,5.34f,6.57f);
    }
    return .18f+.08f*float(V.Now==Phase::Entry)*Beat(float(V.T),5.81f,6.29f,7.91f,9.31f);
}
// После одиночного свистка пёс ещё ждёт второй, затем теряет интерес.
inline double Attention(double T,double Hit,bool Waiting)
{
    if (Hit<0.) return 0.;
    return .67*Ease(T-Hit,0.f,.17f)*(Waiting ? 1.-Ease(T,4.10f,4.62f):1.);
}
struct Track
{
    double X,Y,Turn,Distance,Walk,Focus,Look;
};
inline Track Path(const Take& V)
{
    // В ограде слева проход к машине. Пёс обходит присевшего Утюга со стороны ворот.
    const double T=Since(V);
    const bool Out=Leaving(V);
    const double U=Ease(T,0.f,Out ? 3.9f:2.85f);
    const double D=(Out ? 512.:121.5)*U;
    const auto Ground=Dog::Ground(D,Out);
    const double Pace=4.*U*(1.-U);
    double Focus=0.,Look=15.*std::sin(.87*V.Clock);
    const double Heading=Out ? 4.:-1.;
    if (V.Now==Phase::Source)
    {
        // Услышав голос, поворачивается до первого залпа, независимо от
        // того, сколько игрок ждал у ограды перед выбором.
        Look+=(-18.*Fear(V)-Look)*Ease(V.T,8.12f,8.96f);
    }
    if (V.Now==Phase::Listen)
    {
        Focus=Attention(V.T,V.Hit,V.Pair() && !V.Matched);
        const double Before=Attention(V.RetryAt,V.RetryHit,V.Pair());
        Focus+=RetryWeight(V)*(Before-Focus);
        Look=-18.*Fear(V)+Focus*5.;
        Look+=(Heading-Look)*Ease(V.T,5.38f,6.f);
        // Повтор может начаться прямо во время третьего залпа.
        const double Last=-18.*Startle(V.RetryAt,false)+Before*5.;
        Look+=RetryWeight(V)*(4.-Last)*Ease(V.RetryAt,5.38f,6.f);
    }
    if (V.Now>=Phase::After)
    {
        Focus=V.Matched ? .67-.58*Ease(T,1.3f,2.83f):0.;
        Look=Heading;
    }
    return {Ground.X,Ground.Y,Ground.Turn,Ground.Distance,
            std::min(1.,Pace*4.),Focus,Look};
}
template<class Prop> inline Prop Motion(const Take& V,int I)
{
    if (I<DogBase) return {};
    const auto P=Path(V);
    if (I>=DogBase+Dog::ArmL && I<Total)
    {
        const auto Leg=Dog::Planted(I-DogBase,V.Clock,Since(V),Leaving(V),Fear(V),
            P.X,P.Y,P.Turn,P.Distance,P.Walk);
        return {Leg.At,Leg.Yaw,Leg.Pitch};
    }
    const auto R=Dog::Pose(I-DogBase,V.Clock,P.Distance,P.Walk,Fear(V),P.Focus,P.Look);
    const double W=P.Turn*Dog::Motion::Degree,C=std::cos(W),S=std::sin(W);
    return {{P.X+C*R.At.X-S*R.At.Y,P.Y+S*R.At.X+C*R.At.Y,R.At.Z},P.Turn+R.Yaw,R.Pitch};
}
template<class Light> inline constexpr auto Lights()
{
    return std::array<Light,6>{{
        {{116.,-99.,209.},1.f,.79f,.58f,1310.f,518.f,false},
        {{143.,263.,334.},.46f,.71f,1.f,2080.f,749.f,false},
        {{-313.,-91.,297.},1.f,.39f,.16f,1240.f,589.f,false},
        {{396.,71.,174.},.49f,.81f,1.f,741.f,423.f,false},
        {{84.,-270.,273.},1.f,.18f,.035f,5820.f,910.f,false},
        {{-71.,-124.,152.},.5f,.7f,1.f,252.f,288.f,false}
    }};
}
inline float Dimmer(const Take& V,int I){return I==4 ? Flare(V):1.f;}
inline float Crouch(const Take& V)
{
    if (V.Now==Phase::Entry) return Ease(V.T,7.f,9.f);
    if (V.Now>=Phase::After && Leaving(V)) return 1.f-Ease(Since(V),1.26f,2.72f);
    return 1.f;
}
inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    PosadkaFace::Cue F;
    if (!Friend) return F;
    const float T=float(V.T);
    const bool Follows=V.Now>=Phase::After && Leaving(V);
    const float Away=Follows ? Ease(Since(V),.61f,2.55f):0.f;
    const float Relief=V.Matched && V.Now>=Phase::After ? Ease(Since(V),.9f,2.25f):0.f;
    const float Blink=V.Now==Phase::Listen ? Fear(V):
        V.Now==Phase::Source ? Fear(V)*Ease(V.T,8.72f,9.f):
        V.Now==Phase::After ? Fear(V)*(1.f-Ease(T,0.f,.55f)):0.f;
    F.Glance=-.1f-.76f*Away+.035f*std::sin(float(V.Clock)*1.84f);
    F.Pitch=-.31f+.19f*Crouch(V)+.14f*Away;
    F.Squint=.15f+.53f*Blink;
    F.Brow=.24f+.52f*Blink-.42f*Relief;
    F.Tension=.59f+.31f*Blink-.37f*Relief;
    F.Downturn=.77f-.37f*Relief;
    if (V.Audible() && V.Say().Actor==Voice::Utug)
        PosadkaFace::Say(F,V.Say().Text,SlotTime(V)-.07f,2.83f);
    if (V.Now==Phase::Listen && V.Pair())
        for (double Hit:{V.Hit,V.Second}) if (Hit>=0.)
        {
            const float W=PosadkaFace::Beat(T-float(Hit),0.f,.05f,.14f,.28f);
            F.Round+=.83f*W;F.Jaw+=.095f*W;
        }
    return F;
}
inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones || !Friend) return 0.f;
    const float Clock=float(std::fmod(V.Clock,2512.));
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,true,false);
    const auto F=Face(V,true);
    const float Duck=.89f*Crouch(V);
    auto& P=Layer.Posture;
    P.Focus=1.f;P.Turn=.90f*F.Glance;P.Shoulders=.41f*F.Glance;
    P.Pitch=F.Pitch+.36f*Duck;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    // Не менять решение ног на границе приседа.
    {
        for (int I=0;I<25;++I)
        {
            Bones[I*12+7]-=.51f*Duck;
            Bones[I*12+11]-=.341f*Duck;
        }
        const PosadkaSteps::Stride::Motion Stance{Clock,0,0,0,0,1};
        Stance.Leg(Bones,1.f,true);Stance.Leg(Bones,-1.f,true);
    }
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    PosadkaFirst::Bow(Bones,.046f+.64f*Duck);
    using PosadkaReunion::Gesture::Reach;
    const float Hold=V.Now==Phase::Listen ? Ease(std::max(V.T,V.RetryAt),.41f,1.85f):
        V.Now>=Phase::After ? (Leaving(V) ? 1.f-Ease(Since(V),.21f,1.02f):1.f):0.f;
    if (Duck>0.f)
    {
        Reach(Bones,1.f,{.285f,1.08f,.204f},{.12f,-.61f,.73f},{.66f,-.17f,-.39f},Duck,-.46f);
        Reach(Bones,-1.f,{-.27f,1.12f,.27f},{-.11f,-.46f,.81f},{-.44f,.11f,-.76f},Duck,-.51f);
    }
    if (Hold>0.f)
    {
        // Ладонь раскрыта у носа. Плечо в локальной системе грудной клетки.
        using namespace PosadkaReunion::Gesture;
        using PosadkaRig::Vec;
        const auto Chest=Get(Bones,2);
        const auto A=Axes::Read(Chest);
        const auto Local=[&](Vec Q)->Vec{return {Q.Dot(A.X),Q.Dot(A.Y),Q.Dot(A.Z)};};
        const auto Wrist=PosadkaFirst::Local(Where(V,true),{31.f,22.f,64.f});
        Reach(Bones,-1.f,Local(Wrist+Chest.Point({})*(-1)),Local({.02f,.32f,1.f}),
              Local({.04f,-1.f,.32f}),Hold,-.56f);
    }
    Layer.Clock=0.f;Layer.EyeYaw=.22f*F.Glance;Layer.EyePitch=.27f*F.Pitch;
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
inline Shot Camera(const Take& V)
{
    const double K=Ease(SlotTime(V),0.f,3.f),T=V.T;
    const auto P=Path(V);
    const auto DogEye=[&](int Cut)
    {
        // 858 → 859 продолжают одно движение. Повтор не отбрасывает камеру.
        const double Push=V.Now==Phase::Listen ? 1.:K;
        return Shot{{P.X-122.+Push*5.,P.Y-68.,74.},{P.X-40.,P.Y,68.-15.*Fear(V)},51.,Cut};
    };
    const auto Portrait=[&](int Cut)
    {
        const double H=162.-59.*Crouch(V);
        return Shot{{97.-6.*K,-55.,H-6.},{5.,0.,H},55.,Cut};
    };
    const auto Pair=[&](int Cut)
    {
        return Shot{{117.,-278.+8.*K,95.},{113.,0.,69.},68.,Cut};
    };
    if (V.Now==Phase::Entry)
    {
        if (V.Part()==0) return {{415.-25.*K,-417.,152.},{110.,0.,99.},68.,851};
        if (V.Part()==1) return Portrait(852);
        if (V.Part()==2) return DogEye(853);
        return Pair(854);
    }
    if (V.Now==Phase::Choice) return DogEye(855);
    if (V.Now==Phase::Source) return V.Part()==0 ? Pair(856):V.Part()==1 ? Portrait(857):DogEye(858);
    if (V.Now==Phase::Listen)
    {
        if (T<1.94) return DogEye(859);
        if (T<4.57) return Pair(860);
        return DogEye(861);
    }
    if (V.Now==Phase::After)
    {
        if (V.Part()==0)
            return Leaving(V) ? Shot{{38.,-200.,62.},{P.X*.80,54.,63.},72.,862}:
                Shot{{92.,-147.+14.*K,84.},{98.-48.*K,9.,72.},65.,862};
        if (V.Part()==1) return Portrait(863);
        if (V.Part()==2) return Leaving(V) ?
            Shot{{-125.,-170.,135.},{1.,0.,153.},53.,864}:Shot{{43.,-103.,75.},{49.,19.,67.},46.,864};
        return Portrait(865);
    }
    return Leaving(V) ? Shot{{-129.,-229.,130.},{0.,0.,128.},65.,866}:Pair(866);
}
}
