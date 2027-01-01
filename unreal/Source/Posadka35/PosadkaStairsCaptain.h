// №93. Витя на площадке у башни. Метки и реквизит в см UE,
// цели запястий в локальных метрах P35H. Время от склейки после ответа.
#pragma once
#include "PosadkaStairsPose.h"
#include "PosadkaSummitWalk.h"

namespace PosadkaStairs::Officer
{
using PosadkaSummit::Take;
using PosadkaFirst::Mark;

inline Mark Where(const Take&) {return {391.f,0.f,0.f,180.f};}
inline bool Armed(const Take& V) {return V.AtStairs();}

namespace Detail
{
using namespace PosadkaReunion::Gesture;
using PosadkaTerms::Players::Arm;
using PosadkaTerms::Players::Place;
using PosadkaTerms::Players::Rad;
using PosadkaClash::Acting::Ease;
using PosadkaClash::Acting::Pulse;
using PosadkaClash::Acting::Mix;

struct Motion
{
    float Breath,Calm,Offer,Nod,Lift,Second,Kick,Flinch,Rest,Blink;
    explicit Motion(const Take& V,double Lead=0.)
    {
        const double T=V.StairsTime()+Lead;
        const bool Promise=V.Pick==1,Cover=V.Pick==2;
        Breath=std::sin(float(1.86*T+.47));
        Calm=Promise ? 1.f-Ease(T,2.41,3.45):0.f;
        Offer=Promise ? Pulse(T,.17,1.08,2.14,3.43):0.f;
        Nod=Promise ? Pulse(T,.74,1.12,1.25,1.74):0.f;
        Rest=Cover ? Ease(T,5.31,7.46):Ease(T,6.67,8.38);
        const float Ready=Promise ? 0.f:.51f+.046f*Breath;
        Lift=(Ready+(1.f-Ready)*Ease(T,Promise ? 3.17:3.48,4.29))*(1.f-Rest);
        Second=Cover ? 0.f:Ease(T,4.99,5.91);
        const auto Recoil=[T](double At){return Pulse(T-At,0.,.074,.089,.418);};
        const auto Close=[T](double At){return Pulse(T-At,.018,.066,.104,.237);};
        Kick=Recoil(4.6)+(Cover ? 0.f:Recoil(6.2));
        Flinch=V.Pick==3 ? Pulse(T,5.369,5.521,5.61,6.005):0.f;
        Blink=std::max({Close(4.6),Cover ? 0.f:Close(6.2),V.Pick==3 ? Close(5.35):0.f});
    }
};

inline PosadkaFace::Cue Expression(const Take& V,const Motion& M,double Lead)
{
    const double T=V.StairsTime()+Lead;
    // Взгляд от Утюга к диску и обратно. Когда Царёв прикрывает
    // друга, Витя продолжает следить за ним и смотрит вниз.
    const float Disk=Pulse(T,1.46,2.01,2.52,3.41);
    const float Change=V.Pick==2 ? 0.f:Ease(T,4.81,5.42);
    PosadkaFace::Cue F;
    F.Glance=.109f-.27f*Ease(T,.53,1.46)+.313f*Change+.026f*M.Breath+.06f*M.Flinch;
    F.Pitch=-.034f-.132f*M.Nod-.19f*Disk+.042f*M.Kick-.13f*M.Flinch-.32f*M.Rest;
    F.Squint=.13f+.225f*M.Lift+.126f*M.Kick+.16f*M.Flinch;
    F.Brow=-.19f+.32f*M.Calm+.128f*M.Nod-.21f*M.Lift+.72f*M.Flinch;
    F.Smile=.134f*M.Offer;
    F.Tension=.43f-.21f*M.Calm+.28f*M.Lift+.13f*M.Flinch;
    F.Downturn=.17f+.16f*M.Rest+.24f*M.Flinch;
    F.Jaw=.022f+.011f*M.Breath+.077f*M.Flinch+.026f*M.Rest;
    return F;
}

// Подъём идёт по дуге. После первой отдачи оружие следует за взглядом.
// Положение среза соответствует торцу Props::Pistol из №92.
struct Weapon
{
    Mark Hand;
    float Pitch;
    Weapon(const Take& V,const Motion& M)
    {
        const float W=M.Lift,K=M.Kick,F=M.Flinch,S=M.Second;
        const float Arc=4.f*W*(1.f-W);
        const Vec P=Place(Where(V),{-.251f+W*(.139f-.079f*S)-.054f*F,
            .903f+.51f*W+.041f*Arc+.046f*K-.104f*F+.0038f*M.Breath,
            .091f+.467f*W+.071f*Arc-.042f*K-.132f*F});
        const auto Hero=PosadkaStairs::Where(V,false),Friend=PosadkaStairs::Where(V,true);
        const float X=Hero.X+(Friend.X-Hero.X)*S-P.X,Y=Hero.Y+(Friend.Y-Hero.Y)*S-P.Y;
        const float Yaw=std::remainder(std::atan2(Y,X)/Rad-180.f,360.f);
        Hand={P.X,P.Y,P.Z,180.f+W*Yaw+5.7f*F};
        const float Aim=std::atan2(122.f-2.f*S-P.Z-5.77f,std::hypot(X,Y))/Rad;
        Pitch=-68.f+(Aim+68.f)*W+13.2f*K-11.3f*F+.46f*M.Breath*(1.f-W);
    }
};

inline void Hands(const Motion& M,const Weapon& Gun,float* B)
{
    const auto G=Gun.Hand;
    const float Angle=(G.Yaw-180.f)*Rad,TiltRad=Gun.Pitch*Rad;
    const Vec Forward{-std::sin(Angle)*std::cos(TiltRad),std::sin(TiltRad),
                      std::cos(Angle)*std::cos(TiltRad)};
    const Vec Side{std::cos(Angle),0,std::sin(Angle)};
    const Vec GripPoint{G.Y*.01f,G.Z*.01f,(391.f-G.X)*.01f};
    const float Swing=4.f*M.Lift*(1.f-M.Lift);
    const Vec Wrist=GripPoint+Forward*(-.0517f)+Side*(-.04765f)+Cross(Forward,Side)*.007f;
    Arm(B,-1.f,Wrist,Forward*.96377f+Side*(-.26673f),Side,1.f,-.58f);
    // Сохраняем обхват №92 и отводим край рукава от затвора.
    const auto Forearm=Get(B,10);
    const auto A=Axes::Read(Forearm);
    const float Turn=1.09f-.486f*Swing;
    const Vec Bind{-.1803f,1.093f,-.005f};
    const Vec Across=A.X*std::cos(Turn)+A.Z*std::sin(Turn);
    Axes::Aim(A.Y*(-1),Across).Put(B,10,Bind,Forearm.Point(Bind));

    // Открытая ладонь сначала просит не спешить, затем идёт вниз.
    // В ответ на выстрел Утюга Витя прикрывает грудь левым предплечьем.
    const float H=M.Offer,W=M.Lift,F=M.Flinch;
    const auto Free=Mix({.251f,.893f+.009f*M.Breath,.071f},
        {.182f-.076f*F,1.091f+.16f*F,.248f+.063f*F},W);
    const auto Palm=Mix(Free,{.241f,1.266f-.087f*M.Nod,.403f-.044f*M.Nod},H);
    const auto Fingers=Mix({-.14f-.41f*W,-.94f+.37f*W,.26f+.36f*W},
        {-.104f,.52f-.52f*M.Nod,.82f},H);
    const auto Outside=Mix({.91f,.15f,.17f},{.26f,.74f,-.77f},H);
    Arm(B,1.f,Palm,Fingers,Outside,.24f*(1.f-H)+.28f*W,-.62f);
}
}

inline Mark Grip(const Take& V) {return Detail::Weapon(V,Detail::Motion(V)).Hand;}
inline float Tilt(const Take& V) {return Detail::Weapon(V,Detail::Motion(V)).Pitch;}
inline PosadkaFirst::Point Muzzle(const Take& V)
{
    const Detail::Weapon Gun(V,Detail::Motion(V));
    const auto G=Gun.Hand;
    const double T=Gun.Pitch*Detail::Rad,A=G.Yaw*Detail::Rad;
    const double D=17.*std::cos(T)-5.77*std::sin(T);
    return {G.X+D*std::cos(A),G.Y+D*std::sin(A),G.Z+17.*std::sin(T)+5.77*std::cos(T)};
}
inline PosadkaFace::Cue Face(const Take& V)
{
    return Detail::Expression(V,Detail::Motion(V),0.);
}

inline float Pose(const Take& V,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    const float T=float(V.StairsTime());
    const Detail::Motion M(V);
    const auto F=Detail::Expression(V,M,0.);
    auto Layer=PosadkaDuoPose::State{}.Frame(T,false,false);
    auto& P=Layer.Posture;
    P.Focus=1.f;
    P.Turn=.72f*F.Glance;
    P.Pitch=F.Pitch;
    P.Shoulders=.23f*F.Glance-.076f*M.Lift;
    P.Lean=.029f*M.Lift-.087f*M.Flinch-.011f*M.Offer;
    Gait.Sample(T,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    // Обе подошвы на месте, вес переносится на носки при подъёме руки.
    const float Brace=.27f*M.Lift+.76f*M.Flinch;
    PosadkaSummit::Walk::Detail::Legs({0.,false},Brace,M.Breath,M.Lift,Bones);
    PosadkaFirst::Bow(Bones,.038f+.054f*M.Lift-.061f*M.Kick+.162f*M.Flinch+.02f*M.Nod);
    PosadkaFooting::Align(Rig,Bones,0.f,0.f,0.f);
    Detail::Hands(M,Detail::Weapon(V,M),Bones);

    // Глаза идут к новой цели раньше головы. Рефлекторное зажмуривание
    // начинается только после вспышки.
    const auto Next=Detail::Expression(V,Detail::Motion(V,.134),.134);
    Layer.Clock=0.f;
    Layer.EyeYaw=std::clamp(Next.Glance-.73f*F.Glance,-.25f,.25f);
    Layer.EyePitch=std::clamp(Next.Pitch-.81f*F.Pitch,-.19f,.19f);
    Layer.Gaze(Rig,Bones,2.f);
    return std::max(M.Blink,Layer.Closed);
}
}
