// №77. Первая половина у двери 405, смена оси через крупный план телефона.
#pragma once
#include "PosadkaLotProps.h"
#include "PosadkaBenchHand.h"
#include "PosadkaPassenger.h"

namespace PosadkaLot
{
using PosadkaFirst::Mark;
using PosadkaFirst::Shot;
inline Mark Where(const Take&,bool Friend)
{
    const auto A=Friend ? Mate:Writer;
    return {float(A.X),float(A.Y),0.f,0.f};
}
inline bool Speaking(const Take& V,bool Friend)
{
    return V.Audible() && V.Say().Actor==(Friend ? Voice::Utug:Voice::Tsarev);
}
inline PosadkaPassenger::Mount Receiver(const Take& V,bool Friend)
{
    const int I=Friend ? Recorder:Phone;
    const auto A=Where(V,Friend);
    const auto P=Place(V,I);
    PosadkaPassenger::Mount H({0,0,0,float(Pitch(V,I)),0,0,0,0});
    H.Centre={float(A.Y-P.Y)*.01f,float(P.Z)*.01f,float(P.X-A.X)*.01f};
    return H;
}

inline Shot Camera(const Take& V)
{
    const double K=PosadkaFace::Ramp(LocalTime(V),0.f,float(Seconds));
    const int I=V.Part();
    const auto Close=[&](bool Friend,int Cut)
    {
        if (Friend) return Shot{{89.-5.*K,-19.+7.*K,160.},{24.,51.,157.},57.,Cut};
        return Shot{{91.-6.*K,15.-9.*K,150.+4.*K},{8.,-54.,155.},57.,Cut};
    };
    const auto Insert=[&](int Cut,bool Friend=false)
    {
        const auto P=Place(V,Friend ? Recorder:Phone);
        const double A=Pitch(V,Friend ? Recorder:Phone)*PosadkaPassenger::Rad;
        return Shot{{P.X-16.6*std::cos(A),P.Y+.25,P.Z-16.6*std::sin(A)},P,70.,Cut};
    };
    const auto Edge=[&](int Cut)
    {
        return Shot{{40.+6.*K,-83.+8.*K,98.},{98.,-36.,102.},47.,Cut};
    };
    switch (V.Now)
    {
    case Phase::Entry:
        if (!I) return {{-124.+16.*K,-249.+47.*K,138.},{29.,5.,132.},63.,679};
        if (I==1) return Close(false,680);
        return {{24.+6.*K,-39.+6.*K,159.},{98.,0.,164.},57.,681};
    case Phase::Buzz: return Insert(682);
    case Phase::Reveal:
        if (!I) return V.Muted ? Edge(683):Shot{{25.,13.,11.},{103.,-22.,1.5},53.,684};
        if (I==1) return Close(false,685);
        return Close(true,686);
    case Phase::Choice: return {{-144.,15.,158.},{36.,-2.,141.},67.,687};
    case Phase::After:
        if (V.Pick==1)
        {
            if (I==1) return Insert(689);
            if (I==2) return {{81.,-154.+14.*K,140.},{21.,-51.,147.},60.,690};
            if (I==3) return Insert(691);
            return Close(I==4,I ? 692:688);
        }
        if (!I) return Edge(693);
        if (I==1 && V.Muted && LocalTime(V)>1.11f) return Insert(694,true);
        if (I==3) return Insert(696);
        return Close(I==1,I==1 ? 695:697);
    default:
        return {{-113.,206.+31.*K,141.},{28.,-4.,140.},63.,698};
    }
}
inline float Hush(const Take& V)
{
    return V.Now==Phase::Entry ? PosadkaFace::Beat(float(V.T),2.41f,3.24f,4.62f,5.42f):0.f;
}
// Глаза уходят к двери 405, затем к собеседнику. В подтверждении оба
// остаются в той же стойке, что и в выборе, включая возврат через Tab.
inline float Exchange(const Take& V)
{
    using PosadkaFace::Ramp;
    const float T=float(V.T);
    switch (V.Now)
    {
    case Phase::Entry:return PosadkaFace::Beat(T,.36f,1.35f,4.04f,5.66f);
    case Phase::Reveal:return Ramp(T,4.13f,5.28f);
    case Phase::Choice:case Phase::Review:return 1.f;
    case Phase::After:return 1.f-Ramp(T,0.f,1.24f)+Ramp(T,10.82f,12.26f);
    default:return 0.f;
    }
}

inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    using PosadkaFace::Ramp;
    PosadkaFace::Cue F;
    const float T=float(V.T),A=LocalTime(V),K=Lift(V);
    const float Speak=Speaking(V,Friend) ? Beat(A,0.f,.32f,2.22f,2.72f):0.f;
    const float W=Exchange(V);
    const bool Reveal=V.Now==Phase::Reveal;
    const float Jump=Reveal && !V.Muted ? Beat(T,0.f,.34f,.95f,2.15f):0.f;
    const float Read=Friend ? ShowTape(V):K;
    const float Breath=float(std::sin(1.76*V.Clock));
    const float Start=Friend ? 3.84f:3.52f;
    const float Shock=Reveal ? Beat(T,Start,Start+.33f,Start+.57f,Start+1.34f):0.f;
    const float Clamp=Reveal ? Ramp(T,Start+.2f,Start+1.1f):
        V.Waiting() ? 1.f:V.Now==Phase::After ? 1.f-Beat(T,0.f,1.8f,8.3f,9.6f):0.f;
    const float Swallow=Reveal ? Beat(T,Start+.33f,Start+.46f,Start+.52f,Start+.74f):0.f;
    const float Drop=V.Now==Phase::After ? Beat(T,8.41f,8.77f,9.46f,10.83f):0.f;
    // Царёв слышит «сдала» первым. Пауза, глоток, взгляд через плечо.
    // Утюг успевает посмотреть вслед за ним до своей следующей реплики.
    F.Glance=(Friend ? -1.f:1.f)*((Friend ? .59f:.51f)*(1.f-Read)+
        (Friend ? .79f:.58f)*W+.075f*Jump+.11f*Shock+.029f*Breath+.32f*ShowTape(V));
    F.Pitch=.034f-(Friend ? .58f:.78f)*Read+.027f*Breath-.047f*Speak-.064f*Swallow-.105f*Drop;
    F.Squint=std::clamp(.14f+.075f*Speak+.032f*Breath-.09f*Jump-.1f*Shock+
                        .84f*Swallow+.105f*Clamp+.12f*Drop,0.f,1.f);
    F.Tension=std::clamp((Friend ? .66f:.52f)+.17f*Speak+.29f*Clamp-.13f*Shock+.13f*Drop,0.f,1.f);
    F.Brow=std::clamp((Friend ? -.54f:-.28f)-.16f*Speak+.52f*Jump+.08f*Breath+
                      1.14f*Shock-.25f*Clamp+.22f*Drop,-1.f,1.f);
    F.Downturn=(Friend ? .34f:.43f)*Clamp+.18f*Drop;
    if (Speaking(V,Friend))
    {
        PosadkaFace::Say(F,V.Say().Text,A-.04f,2.67f);
        F.Round=std::clamp(.34f*Speak+.55f*F.Round,0.f,1.f);
        F.Jaw=std::min(F.Jaw,Friend ? .45f:.54f);
        if (!Friend) F.Jaw*=1.f-.52f*Hush(V);
    }
    if (Friend)
    {
        const float Ask=Reveal ? Beat(T,5.94f,6.23f,6.77f,7.6f):0.f;
        F.Brow+=.39f*Ask;
        F.Squint=std::max(F.Squint,Reveal ? .92f*Beat(T,5.61f,5.69f,5.75f,5.93f):0.f);
        F.Round*=.36f;
    }
    return F;
}

// Направляем каждый зрачок из собственного центра. Ближний экран требует
// конвергенции. Для поиска источника голоса сохраняем движение век и головы.
inline void FocusEyes(const Take& V,bool Friend,const PosadkaRig::Model& Rig,float* Bones)
{
    using namespace PosadkaReunion::Gesture;
    const auto A=Where(V,Friend),Other=Where(V,!Friend);
    const auto Screen=Place(V,Friend ? Recorder:Phone);
    const float W=Exchange(V),Read=Friend ? ShowTape(V):V.Now==Phase::After ?
        Lift(V):std::min(1.f,Lift(V)/.58f);
    Site Target{98.,0.,164.};
    const auto Move=[&](Site To,float Weight)
    {
        Target.X+=(To.X-Target.X)*Weight;Target.Y+=(To.Y-Target.Y)*Weight;Target.Z+=(To.Z-Target.Z)*Weight;
    };
    // Между глазами напарника и его губами, пока он говорит. В паузах
    // оставляем микродвижения, не заставляя зрачки повторять ход головы.
    const double Say=Speaking(V,!Friend) ? PosadkaFace::Beat(LocalTime(V),.2f,.49f,1.48f,1.99f):0.;
    Move({Other.X+9.+1.9*std::sin(2.42*V.Clock),Other.Y,164.-4.*Say+.53*std::sin(1.61*V.Clock)},W);
    Move(Screen,Read);
    const Vec Local{float(A.Y-Target.Y)*.01f,float(Target.Z)*.01f,float(Target.X-A.X)*.01f};
    const auto H=Get(Bones,4);
    const auto Basis=Axes::Read(H);
    for (int I=0;I<2;++I)
    {
        const Vec C=Rig.Centers[I],D=Local+H.Point(C)*(-1.f);
        const float X=D.Dot(Basis.X),Y=D.Dot(Basis.Y),Z=D.Dot(Basis.Z);
        const float Yaw=std::clamp(std::atan2(X,Z),-.48f,.48f);
        const float PitchAngle=std::clamp(std::atan2(Y,std::hypot(X,Z)),-.46f,.32f);
        const float Cy=std::cos(Yaw),Sy=std::sin(Yaw),Cp=std::cos(PitchAngle),Sp=std::sin(PitchAngle);
        Axes{{Cy,0,-Sy},{-Sy*Sp,Cp,-Cy*Sp},{Sy*Cp,Sp,Cy*Cp}}.Put(Bones,25+I,C,C);
    }
}

// Пока камера у двери, Утюг берёт диктофон. После показа возвращаем
// суставы по короткой дуге, сохраняя длину плеча и предплечья.
inline void TakeRecorder(const Take& V,float* Bones)
{
    using namespace PosadkaReunion::Gesture;
    if (!V.Muted || V.Pick!=2 || V.Now!=Phase::After) return;
    const float W=PosadkaFace::Beat(float(V.T),.24f,1.62f,6.71f,7.91f);
    if (W<=0.f) return;
    const int Links[]={5,6,7,8,21,23};
    Axes Saved[6];
    for (int I=0;I<6;++I) Saved[I]=Axes::Read(Get(Bones,Links[I]));
    auto Contact=Receiver(V,true);
    Contact.Centre=Contact.Point(-.173f,0.f,0.f);
    PosadkaPassenger::Grip(Contact,Bones,1.f);
    const auto Thumb=Get(Bones,23);
    const Vec Bind{.1463f,.7826f,.0413f};
    const auto A=Axes::Read(Thumb);
    const float C=std::cos(.0478f),S=std::sin(.0478f);
    Axes{A.X*C+A.Y*S,A.Y*C+A.X*(-S),A.Z}.Put(Bones,23,Bind,Thumb.Point(Bind));
    if (W>=1.f) return;
    const auto Put=[&](int I,int Parent,Vec Joint)
    {
        const int J=Links[I];
        Axes::Read(Get(Bones,J)).BlendFrom(Saved[I],W).Put(Bones,J,Joint,Get(Bones,Parent).Point(Joint));
    };
    Put(0,2,{.1803f,1.383f,-.005f});Put(1,5,{.1803f,1.093f,-.005f});
    Put(2,6,{.1803f,.838f,-.005f});Put(3,7,{.1783f,.723f,-.0027f});
    Put(4,8,{.1673f,.6914f,-.0081f});Put(5,7,Bind);
}

inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    using namespace PosadkaReunion::Gesture;
    const auto F=Face(V,Friend);
    const float Clock=float(std::fmod(V.Clock,2512.));
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    auto& P=Layer.Posture;
    P.Focus=1.f;P.Turn=.84f*F.Glance;P.Pitch=F.Pitch;P.Shoulders=.12f*F.Glance;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFirst::Bow(Bones,.055f+.05f*(V.Now==Phase::Reveal ? PosadkaFace::Beat(float(V.T),0.f,.68f,4.46f,5.79f):0.f));
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    if (!Friend)
    {
        const auto H=Receiver(V,false);
        auto Contact=H;
        Contact.Centre=H.Point(-.154f,0.f,0.f);
        PosadkaPassenger::Grip(Contact,Bones,-1.f);
        const auto Thumb=Get(Bones,24);
        const Vec Bind{-.1463f,.7826f,.0413f};
        const auto A=Axes::Read(Thumb);
        const float Angle=.081f-.120f*Touch(V);
        const float C=std::cos(Angle),S=std::sin(Angle);
        const float Roll=.52f*(1.f-Touch(V));
        const auto Tilt=[&](Vec P0)
        {
            return P0*std::cos(Roll)+Cross(H.Forward,P0)*std::sin(Roll)
                +H.Forward*(H.Forward.Dot(P0)*(1.f-std::cos(Roll)));
        };
        Axes{Tilt(A.X*C+A.Y*S),Tilt(A.Y*C+A.X*(-S)),Tilt(A.Z)}.Put(Bones,24,Bind,Thumb.Point(Bind));
        // Левая ладонь вполоборота к Утюгу. Правая остаётся на телефоне.
        Reach(Bones,1.f,{-.044f,1.354f,.226f},{.19f,.98f,.09f},
            {-.44f,.08f,.89f},Hush(V),-.7f);
    }
    else
    {
        TakeRecorder(V,Bones);
        const float Wait=V.Now==Phase::Reveal ? PosadkaFace::Beat(float(V.T),4.83f,5.84f,7.24f,8.37f):0.f;
        Reach(Bones,-1.f,{.026f,1.284f,.243f},{.69f,.15f,.47f},{.13f,-.81f,.38f},Wait,-.52f);
    }
    FocusEyes(V,Friend,Rig,Bones);
    return Layer.Closed;
}
}
