// №36. Ось диалога вдоль Y. Камера, стойки и машины в сантиметрах сцены.
// Подвеска двигает только выставочный кузов. Колёса остаются на покрытии.
#pragma once
#include "PosadkaSpotRun.h"
#include "PosadkaFactoryWheel.h"
#include "PosadkaStrut.h"
#include "PosadkaStepsPose.h"
#include "PosadkaFirstCamera.h"

namespace PosadkaSpot
{
inline PosadkaFirst::Mark Where(bool Friend)
{
    return Friend ? PosadkaFirst::Mark{-151.f,55.f,0.f,-137.f}:PosadkaFirst::Mark{-151.f,-55.f,0.f,137.f};
}
inline double Smooth(double U)
{
    U=std::clamp(U,0.,1.);
    return U*U*(3.-2.*U);
}
inline double After(const Take& V,int Index)
{
    if (V.Hits<=Index) return -1.;
    if (V.Now==Phase::Run) return V.T-V.HitTime[Index];
    return V.Now==Phase::Miss ? -1.:6.;
}
inline double Rise(const Take& V)
{
    if (V.Now==Phase::Miss) return V.Hits ? 1.-Smooth(V.T/.8):0.;
    return Smooth(After(V,0)/.82);
}
inline double Flash(const Take& V)
{
    const double T=After(V,2);
    return Smooth(T/.044)*(1.-Smooth((T-.044)/.22));
}
inline double Drop(const Take& V)
{
    if (V.Now==Phase::Miss) return V.Hits>1 ? 1.-Smooth(V.T/.63):0.;
    const double U=After(V,1);
    return Smooth(U/.49)-.13*Smooth((U-.49)/.17)*(1.-Smooth((U-.66)/.22));
}
inline constexpr int PartCount=18;
inline constexpr int WheelForBrake(int I){return (I<14 ? 1:6)+(I-10)%4;}
inline std::string Asset(const Take& V,int I)
{
    if (I>=10) return PosadkaFactory::Brake(I<14 ? "torp":V.Kit ? "klin":"klassik",(I-10)%4);
    const std::string Model=I<5 ? "torp":V.Kit ? "klin":"klassik";
    constexpr const char* Wheel[]={"","_wheel_fl","_wheel_fr","_wheel_rl","_wheel_rr"};
    return I%5 ? Model+Wheel[I%5]:"spot_"+Model;
}
inline int SideIndex(int I){return I<10 ? int(I>=5):int(I>=14);}
inline PosadkaFirst::Mark Car(const Take& V,int I,const PosadkaFirst::Point* Local=nullptr)
{
    if (I>=10) I=WheelForBrake(I);
    const bool Guest=I>=5;
    const float S=Guest ? 1.f:-1.f;
    const float Yaw=-S*109.f;
    const double R=Yaw*(3.141592653589793/180.);
    if (Local)
        return {float(25.+Local->X*std::cos(R)-Local->Y*std::sin(R)),
                float(S*324.+Local->Y*std::cos(R)+Local->X*std::sin(R)),float(Local->Z),Yaw};
    const int Corner=I%5-1;
    if (Corner<0)
        return {25.f,S*324.f,.4f-(Guest==V.Guest() ? 5.5f*float(Drop(V)):0.f),Yaw};
    const auto W=PosadkaDamage::StockHub(!Guest ? 3:V.Kit ? 2:1,Corner);
    return {float(25.+W.X*std::cos(R)-W.Y*std::sin(R)),float(S*324.+W.Y*std::cos(R)+W.X*std::sin(R)),28.48f,Yaw};
}
inline PosadkaFirst::Shot Camera(const Take& V)
{
    const double D=Smooth(V.T/2.5),S=V.Guest() ? 1.:-1.;
    switch (V.Now)
    {
    case Phase::Opening:
        if (V.T<.93) return {{-839.+75.*Smooth(V.T/.93),-48.,247.},{40.,0.,161.},83.,100};
        return {{-251.,-15.+8.*D,154.},{-167.,47.,161.},46.,101};
    case Phase::Reply:
        return {{-251.,14.-9.*D,155.},{-166.,-49.,159.},46.,102};
    case Phase::Choose:
        return {{-313.,-5.,142.},{-156.,0.,149.},65.,103};
    case Phase::Run:
        if (V.T<1.95) return {{-542.+44.*D,S*(135.+52.*D),119.},{12.,S*322.,87.},59.,104};
        if (V.T<3.52)
        {
            const auto W=Car(V,V.Guest() ? 6:2);
            return {{W.X-139.+12.*Smooth((V.T-1.95)/1.57),W.Y-43.*S,39.},{W.X,W.Y,32.},65.,105};
        }
        return {{-498.+29.*Smooth((V.T-3.52)/2.),S*136.,67.},{15.,S*337.,78.},57.,106};
    case Phase::Miss:
        return {{-259.,21.,149.},{-168.,-48.,158.},47.,107};
    case Phase::Applause:
        return {{-761.-72.*D,S*(136.-67.*D),161.+113.*D},{52.,S*80.,162.},85.,108};
    case Phase::Last:
        return {{-266.,21.-12.*D,158.},{-163.,-46.,159.},46.,109};
    default:
        return {{-330.-29.*D,21.,151.},{-151.,0.,143.},63.,110};
    }
}
inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    const float T=float(std::min(V.T,12.)),S=Friend ? 1.f:-1.f;
    const bool Say=*V.Who() && (V.Now==Phase::Reply || V.Now==Phase::Last || V.Now==Phase::Miss)!=Friend;
    const bool Worry=V.Now==Phase::Miss,Ready=V.Now==Phase::Run;
    const bool Cheer=V.Now==Phase::Last || V.Now==Phase::Applause || V.Now==Phase::Review;
    const float Shift=Beat(T,.06f,.19f,.84f,1.28f);
    PosadkaFace::Cue F;
    F.Glance=S*(.22f+.14f*Shift)+.024f*std::sin(float(std::fmod(V.Clock,1100.))*3.f);
    F.Pitch=Ready ? -.18f:-.03f+.061f*Shift;
    F.Brow=(Worry ? -.62f:Ready ? -.33f:Say ? .31f:.17f)*Shift;
    F.Squint=.09f+.29f*float(Flash(V))+(Worry ? .37f:.11f)*Shift;
    F.Tension=Worry ? .77f:Ready ? .58f:.17f;
    F.Smile=Cheer ? (Friend ? .39f:.31f)*Beat(T,.18f,.79f,1.35f,2.64f):0.f;
    if (V.Now==Phase::Choose)
    {
        F.Brow+=Friend ? .28f*Beat(T,.88f,1.12f,1.41f,1.79f):-.31f*Beat(T,.59f,.89f,1.30f,1.71f);
        F.Squint+=Friend ? 0.f:.18f*Beat(T,1.13f,1.44f,1.62f,2.f);
    }
    if (Say) PosadkaFace::Say(F,V.Line(),T-.06f,2.03f);
    return F;
}
inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    const auto F=Face(V,Friend);
    const float Clock=float(std::fmod(V.Clock,1100.)),T=float(std::min(V.T,12.)),S=Friend ? 1.f:-1.f;
    const float Nod=PosadkaFace::Beat(T,.16f,.47f,.54f,.88f);
    const float Signal=PosadkaFace::Beat(T,.1f,.54f,1.14f,1.92f);
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    auto& P=Layer.Posture;
    P.Focus=1;P.Pitch=F.Pitch-.084f*Nod;P.Turn=F.Glance*.88f;
    P.Lean+=S*.044f*Signal;P.Shoulders+=S*.1f*Signal;
    Layer.ShotEyes(F.Glance,F.Pitch);
    using PosadkaFace::Beat;
    float Focus=0.f;
    if (V.Now==Phase::Choose)
    {
        // План 103. На «Кого ставим?» Утюг раскрывает ладонь к напарнику.
        // Царёв слушает и только потом кивает. Сначала глаза, затем плечи.
        const float R=T-(Friend ? 0.f:.21f);
        Focus=Beat(R,.07f,.35f,1.89f,2.26f);
        const float Turn=Beat(R,.15f,.63f,1.94f,2.51f);
        const float Chest=Beat(R,.22f,.73f,2.f,2.58f);
        P.Turn+=(S*.43f-P.Turn)*Turn;
        P.Shoulders+=S*(.20f*Chest-.1f*Signal);
        P.Lean-=S*.034f*Signal;
        P.Pitch=F.Pitch+Turn*.04f+(Friend ? .052f*Beat(T,.41f,.67f,.76f,1.12f):
                                               -.107f*Beat(T,1.17f,1.44f,1.51f,1.91f));
    }
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    PosadkaFirst::Bow(Bones,.05f+.08f*std::max(0.f,-F.Pitch));
    using PosadkaReunion::Gesture::Reach;
    if (V.Now==Phase::Choose)
    {
        if (Friend)
        {
            const float Show=Beat(T,.17f,.83f,1.65f,2.38f);
            const float Open=Beat(T,.63f,1.14f,1.51f,1.99f);
            Reach(Bones,-1,{-.20f+.09f*Open,1.48f-.12f*Open,.25f+.15f*Open},
                  {.21f,.95f-.50f*Open,.28f+.62f*Open},{-.31f,.91f,-.31f},Show,-.08f);
        }
    }
    else if (V.Now==Phase::Run)
    {
        const int Hand=Friend ? 0:1;
        const float B=float(After(V,Hand));
        const float Up=PosadkaFace::Beat(B,0.f,.19f,.41f,.86f);
        if (Friend || V.Assist) Reach(Bones,S,{.37f*S,1.58f,.39f},{.78f*S,.31f,.19f},{0,.84f,-.23f},Up,.26f);
    }
    else if (V.Now==Phase::Applause || (V.Now==Phase::Reply || V.Now==Phase::Miss || V.Now==Phase::Last)!=Friend)
        Reach(Bones,S,{.33f*S,V.Now==Phase::Applause ? 1.65f:1.21f,.35f},{.77f*S,.28f,.32f},{0,.82f,-.23f},Signal,.24f);
    Layer.Gaze(Rig,Bones,2.f);
    if (Focus>0.f)
    {
        // Голову уже наклонили дыхание и кивок. Компенсируем в локальных
        // осях головы, оставляем моргание и возвращаем саккады при ожидании.
        using PosadkaReunion::Gesture::Get;
        const auto Head=Get(Bones,4);
        const float Yaw=Where(Friend).Yaw*.01745329252f;
        const PosadkaRig::Vec Axis{S*std::cos(Yaw),Friend ? .014f:-.014f,-S*std::sin(Yaw)};
        const float X=Axis.Dot(Head.Rotate({1,0,0}));
        const float Y=Axis.Dot(Head.Rotate({0,1,0}));
        const float Z=Axis.Dot(Head.Rotate({0,0,1}));
        Layer.EyeYaw=std::clamp(std::atan2(-X,Z),-.35f,.35f);
        Layer.EyePitch=std::clamp(std::asin(std::clamp(Y,-1.f,1.f)),-.2f,.18f);
        Layer.Clock=0.f;
        float Rest[27*12]{};
        std::memcpy(Rest+25*12,Bones+25*12,24*sizeof(float));
        Layer.Gaze(Rig,Bones,2.f);
        PosadkaReunion::Gesture::BlendEyes(Rig,Rest,Bones,Focus);
    }
    return Layer.Closed;
}
}
