// Гараж БПАН. У верстака Царёв слева, Утюг остаётся рядом с инструментом.
// Камеры и точки контакта в сантиметрах UE, анимация в метрах рига.
#pragma once
#include "PosadkaAdvanceProps.h"
#include "PosadkaFirstPose.h"
#include "PosadkaExpression.h"
#include "PosadkaBenchHand.h"

namespace PosadkaAdvance
{
using PosadkaFirst::Mark;
using PosadkaFirst::Shot;
inline Mark Where(bool Friend){return {0.f,Friend ? 50.f:-50.f,0.f,0.f};}
inline float LocalTime(const Take& V){return float(std::clamp(V.T-2.*V.Part(),0.,2.));}
inline Shot Camera(const Take& V)
{
    const double U=PosadkaFace::Ramp(LocalTime(V),0.f,2.f);
    const int I=V.Part();
    const auto Close=[&](bool Friend)
    {
        const double S=Friend ? 1.:-1.;
        return Shot{{106.-9.*U,-24.*S,162.+4.*U},{5.,45.*S,156.},43.,Friend ? 305:306};
    };
    switch (V.Now)
    {
    case Phase::Entry:
        if (!I) return {{212.-17.*U,-48.+23.*U,159.},{5.,0.,146.},63.,304};
        return Close(I==2);
    case Phase::Bench:
        return {{32.,0.,192.},{68.,0.,96.},65.,307};
    case Phase::Inspect:
        if (I) return Close(V.Item==1);
        if (V.Item==1) return {{44.+6.*U,-54.+6.*U,171.},{67.,-32.,105.},51.,308};
        return {{41.+6.*U,53.-6.*U,164.},{65.,32.,97.},51.,309};
    case Phase::Choose:return {{139.,-12.,189.},{32.,0.,122.},72.,310};
    case Phase::Tune:return {{32.,0.,159.},{57.,0.,99.},46.,311};
    case Phase::Trial:
        if (!I) return {{42.,9.-7.*U,152.},{56.,0.,99.},50.,312};
        return Close(V.Gain!=V.Need());
    case Phase::Live:
        if (!I) return {{33.+8.*U,0.,173.},{61.,0.,101.},61.,313};
        if (I==1) return Close(V.Speaker()==Voice::Utug);
        return {{177.-10.*U,17.,151.},{9.,0.,149.},63.,314};
    case Phase::Answer:
        if (V.T<3.8) return Close(I==1);
        // Переход на бланк опережает реплику. Время крупного плана непрерывно сквозь смену говорящего.
        return {{33.+6.*PosadkaFace::Ramp(float(V.T),3.8f,6.f),V.Pick==1 ? -47.:47.,160.},
            {45.,V.Pick==1 ? -32.:32.,92.},51.,315};
    case Phase::Review:
        // Та же камера для трёх исходов. Оба края стола и квитанция остаются в кадре.
        if (!I) return {{45.+5.*U,0.,258.-6.*U},{78.,0.,100.},71.,316};
        return {{193.+18.*U,38.-28.*U,148.},{11.,0.,150.},61.,317};
    default:return {{211.,0.,154.},{10.,0.,146.},63.,304};
    }
}

namespace AtBench
{
using PosadkaRig::Vec;
struct Aim
{
    float Turn,Pitch;
    Vec Point; // точка в сантиметрах UE
};

inline Aim Focus(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    using PosadkaFace::Ramp;
    const float D=float(V.T),S=Friend ? -1.f:1.f;
    const Aim Partner{S*1.035f,0.f,
        {Friend ? 5.5f:6.5f,Where(!Friend).Y*.76f,Friend ? 165.3f:164.4f}};
    const auto OnTable=[&](Vec P)
    {
        // Угол взгляда на ближнюю и дальнюю части скользящей квитанции.
        const float X=P.X-12.f,Y=P.Y-Where(Friend).Y*.94f;
        return Aim{.73f*std::atan2(Y,X),.825f*std::atan2(P.Z-166.f,std::hypot(X,Y)),P};
    };
    // Все развилки начинаются и заканчиваются у индикатора. На паузах
    // герой переводит взгляд по шкале, даже если T стоит в начале фазы.
    const float Clock=float(std::fmod(V.Clock,2512.));
    const Aim Meter=OnTable({62.f,S*2.2f*std::sin(Clock*(Friend ? 1.13f:1.37f)+S),99.f});
    Aim A=Meter;
    const auto Look=[&](const Aim& To,float W)
    {
        // Сначала переводим глаза, затем доворачиваем плечи и шею.
        A.Turn+=(To.Turn-A.Turn)*W;
        A.Pitch+=(To.Pitch-A.Pitch)*W;
        A.Point=A.Point+(To.Point+A.Point*(-1))*(W+.48f*W*(1.f-W));
    };
    switch (V.Now)
    {
    case Phase::Entry:
        Look(Partner,Beat(D,Friend ? 1.27f:1.46f,Friend ? 1.96f:2.15f,4.93f,5.91f));
        break;
    case Phase::Inspect:
    {
        const bool Owner=(V.Item==2)==Friend;
        const auto Item=OnTable(V.Item==1 ? Vec{56,-32,105.5f}:Vec{53,32,99});
        Look(Item,Ramp(D,Owner ? .01f:.15f,Owner ? .50f:.70f));
        Look(Partner,Ramp(D,Owner ? 1.76f:1.56f,Owner ? 2.44f:2.29f));
        Look(Meter,Ramp(D,3.22f,3.98f));
        break;
    }
    case Phase::Trial:
        Look(OnTable({49,0,101.5f}),Beat(D,.01f,Friend ? .59f:.41f,.92f,1.58f));
        if (V.Gain==V.Need()) Look(Partner,Beat(D,2.16f,2.86f,3.14f,3.98f));
        break;
    case Phase::Live:
        Look(OnTable({72,0,99.07f}),Beat(D,.08f,.59f,1.29f,2.15f));
        Look(Partner,Beat(D,Friend ? 1.29f:1.42f,Friend ? 2.f:2.17f,3.67f,4.35f));
        break;
    case Phase::Answer:
    {
        const auto SlipAt=Place(V,Slip);
        Look(Partner,Ramp(D,Friend ? .31f:.05f,Friend ? 1.07f:.76f));
        Look(OnTable({float(SlipAt.X),float(SlipAt.Y),92.1f}),Ramp(D,3.48f,4.44f));
        Look(Meter,Ramp(D,5.27f,5.97f));
        break;
    }
    case Phase::Review:
        Look(Partner,Beat(D,Friend ? 1.79f:1.56f,Friend ? 2.48f:2.28f,3.28f,3.98f));
        break;
    default:break;
    }
    return A;
}

inline void Watch(Vec Point,bool Friend,const PosadkaRig::Model& Rig,float* Bones)
{
    using namespace PosadkaReunion::Gesture;
    const auto Local=PosadkaFirst::Local(Where(Friend),Point);
    const auto Head=Get(Bones,4);
    const auto A=Axes::Read(Head);
    // Шарниры глаз живут в системе головы, а не в системе актёра.
    for (int I=0;I<2;++I)
    {
        const Vec C=Rig.Centers[I],D=Local+Head.Point(C)*(-1);
        const float X=D.Dot(A.X),Y=D.Dot(A.Y),Z=D.Dot(A.Z);
        const float Yaw=std::clamp(std::atan2(X,Z),-.38f,.38f);
        const float Pitch=std::clamp(std::atan2(Y,std::hypot(X,Z)),-.36f,.27f);
        const float Cy=std::cos(Yaw),Sy=std::sin(Yaw),Cp=std::cos(Pitch),Sp=std::sin(Pitch);
        Axes{{Cy,0,-Sy},{-Sy*Sp,Cp,-Cy*Sp},{Sy*Cp,Sp,Cy*Cp}}.Put(Bones,25+I,C,C);
    }
}

inline PosadkaFace::Cue Expression(const Take& V,bool Friend,const Aim& Target)
{
    using PosadkaFace::Beat;
    PosadkaFace::Cue F;
    const float T=LocalTime(V),D=float(V.T);
    const bool Talk=V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev);
    const float W=Beat(T,.03f,.42f,1.39f,1.95f);
    F.Glance=Target.Turn;
    F.Pitch=Target.Pitch;
    switch (V.Now)
    {
    case Phase::Entry:
        F.Brow=(V.Solo ? -.6f:.30f)*W;
        F.Tension=(V.Solo ? .68f:.21f)*W;
        if (Friend && V.Sorry) F.Smile=.25f*Beat(D,4.1f,4.9f,5.2f,5.97f);
        break;
    case Phase::Inspect:
    {
        const bool Owner=(V.Item==2)==Friend;
        F.Brow=(Owner ? -.24f:.3f)*W;
        F.Tension=(Owner ? .41f:.21f)*Beat(D,.18f,1.3f,2.33f,3.86f);
        F.Squint=(Owner ? .18f:.09f)*W;
        break;
    }
    case Phase::Trial:
    {
        const float Flinch=V.Gain>V.Need() ? Beat(D,.32f,.56f,.71f,1.51f):0.f;
        F.Squint=.48f*Flinch;
        F.Pitch+=.14f*Flinch;
        F.Brow=(V.Gain==V.Need() ? .34f:-.39f)*W;
        break;
    }
    case Phase::Live:
    {
        const float Relief=Beat(D,1.46f,2.35f,3.52f,4.3f);
        F.Smile=(Friend ? .5f:.37f)*Relief;
        F.Brow=.34f*W;
        F.Squint=.13f*Relief;
        break;
    }
    case Phase::Answer:
    {
        // Утюг прижимает губы ещё до «Сам клиентам позвони».
        // Реакция на отцовский ящик переживает границу первой реплики.
        const bool Box=V.Pick==2;
        const float Hold=Beat(D,Friend ? .27f:.01f,1.23f,3.52f,5.73f);
        F.Tension=Hold*(Box ? (Friend ? .88f:.55f):(Friend ? .32f:.61f));
        F.Brow=Box && Friend ? -.71f*Hold:Friend ? .37f*W:-.31f*W;
        F.Squint=F.Tension*.3f;
        break;
    }
    case Phase::Review:
        if (!V.Ready())
        {
            F.Brow=(V.Pick==2 ? -.41f:.24f)*W;
            F.Tension=(V.Pick==2 ? .51f:.19f)*W;
        }
        break;
    default:break;
    }
    if (Talk)
    {
        F.Pitch-=.075f*Beat(T,.44f,.71f,.78f,1.f);
        PosadkaFace::Say(F,V.Line(),T-.05f,1.82f);
    }
    return F;
}
}

inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    return AtBench::Expression(V,Friend,AtBench::Focus(V,Friend));
}

inline float Press(const Take& V,bool Friend)
{
    if (V.Now==Phase::Inspect && (V.Item==2)==Friend)
        return PosadkaFace::Beat(float(V.T),.02f,.64f,1.54f,2.2f);
    if (V.Now==Phase::Trial && !Friend)
        return PosadkaFace::Beat(float(V.T),.01f,.58f,.92f,1.66f);
    return 0.f;
}
inline PosadkaRig::Vec Target(const Take& V,bool Friend)
{
    if (V.Now==Phase::Trial) return {-.50f,1.015f,.49f};
    return Friend ? PosadkaRig::Vec{.18f,.99f,.53f}:PosadkaRig::Vec{-.18f,1.055f,.56f};
}
inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    const float Clock=float(std::fmod(V.Clock,2512.));
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    const auto Aim=AtBench::Focus(V,Friend);
    const auto F=AtBench::Expression(V,Friend,Aim);
    const float K=Press(V,Friend);
    auto& P=Layer.Posture;
    // В смокинге воротник привязан к груди. При взгляде на друга
    // Утюг помогает плечами, сохраняя суммарный угол и траекторию рук.
    const float Share=Friend ? .16f*(1.f-K):0.f;
    P.Focus=1.f;
    P.Turn=F.Glance*(1.f+.27f*K-Share);
    P.Shoulders=F.Glance*(.36f-.27f*K+Share);
    P.Pitch=F.Pitch+.09f*K;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFirst::Bow(Bones,.035f-.17f*F.Pitch+.11f*K);
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    const bool Talk=V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev);
    const float T=LocalTime(V);
    const float Speak=Talk && V.Now!=Phase::Inspect ? PosadkaFace::Beat(T,.04f,.67f,1.09f,1.91f):0.f;
    const float Pull=Friend && V.Now==Phase::Answer && V.Pick==2 ? PosadkaFace::Beat(float(V.T),.63f,1.41f,3.32f,3.94f):0.f;
    PosadkaBenchHand::Hand(Friend,Bones,K,Target(V,Friend),T,Speak,Pull);
    AtBench::Watch(Aim.Point,Friend,Rig,Bones);
    return Layer.Closed;
}
}
