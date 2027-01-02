// №68. Утюг слышен по линии, Царёв один в той же аппаратной.
// Вид сверху оставляет левый канал слева. Пустое место товарища входит в финал.
#pragma once
#include "PosadkaLeftProps.h"
#include "PosadkaStudioStage.h"

namespace PosadkaLeft
{
using PosadkaFirst::Shot;
inline PosadkaFirst::Mark Where(bool Friend){return PosadkaStudio::Where(Friend);}
inline float Syllable(const Take& V){return float(std::clamp(V.T-Seconds*V.Part(),0.,Seconds));}
inline bool Talk(const Take& V){return V.Audible() && V.Say().Actor==Voice::Tsarev;}

inline Shot Camera(const Take& V)
{
    const int I=V.Part();
    // Разговор по телефону включает два такта без монтажной склейки.
    const double U=V.Now==Phase::Reply && V.Pick==2 && (I==1 || I==2)
        ? PosadkaFace::Ramp(float(V.T),float(Seconds),float(3.*Seconds))
        : PosadkaFace::Ramp(Syllable(V),0.f,float(Seconds));
    const auto Close=[&](int Cut,double Side,double Fov=45.)
    {
        const double Raise=Cut==541 || Cut==547 ? 3.:0.;
        return Shot{{116.-15.*U,-49.+Side,157.+4.*U},{9.,-49.,156.+Raise},Fov,Cut};
    };
    const auto Board=[&](int Cut){return Shot{{30.,-35.,184.},{54.,-35.,103.},75.,Cut};};
    const auto Line=[&](int Cut){return Shot{{46.+3.*U,0.,144.-3.*U},{77.,0.,101.65},38.,Cut};};
    switch (V.Now)
    {
    case Phase::Entry:
        if (!I) return {{184.-21.*U,66.-13.*U,154.},{3.,-18.,141.},66.,528};
        if (I==1) return {{35.,-50.+4.*U,177.-5.*U},{55.,-51.,102.},47.,529};
        return {{117.-12.*U,-27.,148.+6.*U},{9.,-49.,158.},47.,530};
    case Phase::Desk:return Board(531);
    case Phase::Listen:
        if (!I) return {{32.+4.*U,-21.,156.-4.*U},{54.,-20.,103.},58.,532};
        return Close(533,38.,41.);
    case Phase::Choose:
        // С первого нажатия E держим вставку на входе пульта. Смена
        // записи не дёргает камеру и не выглядит ответом с той стороны.
        if (V.Preview) return {{35.,-50.,177.},{55.,-51.,102.},47.,529};
        return {{168.,52.,157.},{6.,-38.,144.},52.,534};
    case Phase::Verse:
        if (V.Pick==2) return I==1 ? Line(535):Close(I ? 537:536,49.,43.);
        if (!I) return {{39.+5.*U,-25.,168.},{54.,-19.,103.},51.,538};
        if (I==1) return Close(539,66.,42.);
        if (V.Pick==3) return {{66.,-8.,170.},{93.,-46.,101.7},42.,540};
        return Close(541,22.,44.);
    case Phase::Beat:return {{58.,-46.,156.},{93.,-46.,101.7},42.,542};
    case Phase::Reply:
        if (!I && V.Pick==2) return Line(543);
        if (!I) return {{65.+6.*U,-39.,143.-2.*U},{93.,-46.,101.7},42.,544};
        if (I==2 && V.Pick!=2) return {{28.+3.*U,55.,169.-4.*U},{51.,55.,100.6},56.,545};
        return Close(I==3 ? 547:546,I==3 ? 25.:52.,44.);
    default:return {{185.,23.,158.},{0.,-4.,135.},64.,548};
    }
}

inline float Dimmer(const Take& V,int I)
{
    if (I==5) return V.Now==Phase::Listen ? 1.f:.28f+.72f*Controls::Monitor(V);
    if (I==6) return .04f+.96f*(V.Window() ? 1.f:Controls::Answer(V));
    if (I==2) return V.Now==Phase::Verse && V.Pick!=2 ? 1.f:.49f;
    return 1.f;
}

inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    PosadkaFace::Cue F;
    if (Friend) return F;
    const float L=Syllable(V),D=float(V.T);
    // Начинаем с экрана входов. Услышав знакомое слово, Царёв отрывается
    // от пульта раньше конца цитаты. Стук слышит лишь после отправки.
    const float Lift=V.Now==Phase::Entry ? Beat(D,4.29f,5.23f,6.43f,7.17f):0.f;
    const float Listen=V.Now==Phase::Listen ? Beat(D,.34f,1.31f,3.57f,4.73f):0.f;
    const float Verse=V.Now==Phase::Verse ? Beat(D,1.27f,2.12f,6.52f,7.18f):0.f;
    const float Knock=V.Now==Phase::Reply && V.Pick!=2 ? Beat(D,.49f,.95f,2.85f,4.62f):0.f;
    const float Call=V.Now==Phase::Reply && V.Pick==2 ? Beat(D,.27f,.98f,7.84f,9.52f):0.f;
    const float Memory=V.Now==Phase::Reply && V.Pick!=2 ? Beat(D,3.53f,4.78f,6.24f,7.47f):0.f;
    const float Relief=V.Now==Phase::Reply ? Beat(D,7.35f,8.37f,8.92f,9.59f):0.f;
    const float Accent=Talk(V) ? Beat(L,.08f,.48f,.87f,1.99f):0.f;
    F.Glance=.13f+.10f*Lift+.39f*Listen+(V.Pick==2 ? .42f:-.45f)*Verse+.48f*Call+.78f*Memory;
    F.Pitch=-.53f+.58f*Lift+.27f*Listen+.58f*Verse+.59f*Knock+.4f*Call+.49f*Relief-.07f*Accent;
    F.Tension=.19f+.31f*Listen+.19f*Verse+.29f*Call-.14f*Relief;
    F.Brow=-.22f+.31f*Lift+.59f*Knock+.53f*Call+.12f*Accent+.25f*Relief;
    F.Squint=.07f+.15f*Accent+.16f*Memory+.18f*Relief;
    F.Smile=.38f*Relief+(V.Match==V.Playing && V.Result==2 ? .19f*Listen:0.f);
    if (Talk(V)) PosadkaFace::Say(F,V.Say().Text,L-.04f,2.28f);
    return F;
}

inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    const float Clock=float(std::fmod(V.Clock,2512.));
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    const auto F=Face(V,Friend);
    const float K=Controls::Grip(V),Travel=Controls::Throw(V);
    auto& P=Layer.Posture;
    P.Focus=1.f;P.Turn=F.Glance;
    P.Shoulders=F.Glance*(.36f-.27f*K);
    P.Lean+=.022f*Travel;
    P.Pitch=F.Pitch+.093f*Travel;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFirst::Bow(Bones,.035f-.17f*F.Pitch+.11f*Travel);
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    if (!Friend)
    {
        const auto Cap=Place(V,LeftKey);
        const float L=Syllable(V);
        const float Gesture=Talk(V) ? PosadkaFace::Beat(L,.09f,.76f,1.17f,2.19f):0.f;
        PosadkaBenchHand::Hand(false,Bones,K,{-.32f,1.038f,float(.01*Cap.X)},L,Gesture,0.f);
    }
    Layer.Clock=0.f;
    Layer.EyeYaw=std::clamp(.44f*F.Glance,-.245f,.245f);
    Layer.EyePitch=.34f*F.Pitch;
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
