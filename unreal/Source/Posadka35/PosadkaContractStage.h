// №49 «Без копии». Утюг у стола. Антон за камерой, пустое место
// Царёва появляется в первом общем плане и заполняется лишь по выбору игрока.
#pragma once
#include "PosadkaContractRun.h"
#include "PosadkaStepsPose.h"
#include "PosadkaFirstCamera.h"

namespace PosadkaContract
{
using PosadkaFirst::Mark;
using PosadkaFirst::Point;
using PosadkaFirst::Shot;
inline Mark Where(bool Friend){return {0.f,Friend ? 46.f:-56.f,0.f,0.f};}
inline float LocalTime(const Take& V){return float(std::clamp(V.T-2.*V.Part(),0.,2.));}

inline Shot Camera(const Take& V)
{
    const int I=V.Part();
    const auto Ease=[](double T){T=std::clamp(T,0.,1.);return T*T*(3.-2.*T);};
    const double U=Ease(LocalTime(V)*.5);
    // Направление чтения листов совпадает со взглядом актёра. Подзаголовок
    // и строка условия остаются в узкой части кадра при движении к листу.
    const auto Insert=[](double X,double Y,double Z,double K,double Fov,int Cut)
    {
        return Shot{{X-14.+K*3.,Y,140.-K*2.},{X,Y,Z},Fov,Cut};
    };
    const auto Utug=[](double K)
    {
        return Shot{{115.-K*12.,11.+K*3.,157.+K*4.},{7.,42.,160.},42.,257};
    };
    const auto Side=[](double K)
    {
        return Shot{{117.-K*14.,-52.,136.+K*5.},{14.,36.,147.},53.,266};
    };
    switch (V.Now)
    {
    case Phase::Entry:
        if (!I) return {{239.-36.*U,-83.+24.*U,171.-14.*U},{0.,7.,128.},57.,256};
        if (I==1) return Utug(U);
        return Side(U);
    case Phase::Desk:
        return {{-8.,-7.,208.},{55.,-7.,96.},52.,258};
    case Phase::Read:
        if (!I) return Insert(55.6-.5*U,8.,96.1,U,60.,259);
        return Insert(59.2-U,-19.,96.1,U,37.,260);
    case Phase::Case:
        if (!I) return Insert(53.,-51.,97.1,U,46.,261);
        return Utug(U);
    case Phase::Tape:
        if (!I) return Insert(53.,-35.,96.85,U,49.,262);
        return Utug(U);
    case Phase::Stamp:
        // Один почти отвесный план. Ось движения листа горизонтальна,
        // видны исходное положение, удар по листу или мимо и возврат.
        return {{68.,-8.,210.-2.*Ease(V.T/4.)},{68.,-18.,96.},35.,263};
    case Phase::Miss:
        return {{92.,89.-6.*U,156.},{8.,50.,157.},46.,264};
    case Phase::Seal:
        if (!I) return Insert(47.,-15.,96.1,U,26.,265);
        return Utug(U);
    case Phase::Choose:return Side(0.);
    case Phase::Answer:
        // В кадре каждый раз уже подписанная строка. Не показываем
        // появление чернил без кончика ручки или подпись за товарища.
        if (!I) return Utug(U);
        if (I==4) return V.Pair() ? Shot{{192.+19.*U,42.+18.*U,168.},{0.,-1.,146.},64.,271}:Side(U);
        if (V.T<4.6)
        {
            const double K=Ease((V.T-2.)/2.6);
            if (!V.Pair()) return Side(K);
            return {{193.-26.*K,40.-34.*K,162.},{0.,-6.,149.},61.,267};
        }
        if (V.T<5.7) return Insert(46.4,12.5,96.1,Ease((V.T-4.6)/1.1),25.,269);
        if (!V.Pair()) return Utug(Ease((V.T-5.7)/2.3));
        if (V.T<6.6) return Utug(Ease((V.T-5.7)/.9));
        return Insert(46.4,8.,96.1,Ease((V.T-6.6)/1.4),30.,270);
    case Phase::Review:
        if (!V.Pair()) return Utug(U);
        if (!V.Ready()) return {{115.-9.*U,-14.,164.},{8.,-51.,161.},40.,268};
        break;
    default:break;
    }
    return {{205.,-46.,163.},{0.,-3.,144.},60.,271};
}

inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    PosadkaFace::Cue F;
    if (!Friend && !V.Pair()) return F;
    const bool Talk=V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev);
    const float T=LocalTime(V),D=float(V.T),S=Friend ? -1.f:1.f;
    const float Look=Beat(T,.06f,.46f,1.19f,1.93f);
    const float Nod=Beat(T,.43f,.69f,.73f,1.11f);
    const int I=V.Part();
    switch (V.Now)
    {
    case Phase::Entry:
        F.Glance=-(I==2 ? .52f:I==1 ? .71f:.21f)*Look;
        F.Pitch=-(I==2 ? .48f:.12f)*Look;
        F.Brow=(I==1 ? .43f:-.38f)*Look;
        F.Tension=.47f*Look;F.Squint=.13f*Look;
        break;
    case Phase::Read:case Phase::Case:case Phase::Tape:case Phase::Stamp:case Phase::Seal:
    {
        // Сначала взгляд в строку, затем возвращение к Антону.
        const bool Qte=V.Now==Phase::Stamp;
        const float Read=Beat(D,.02f,.48f,Qte ? 3.41f:1.94f,Qte ? 4.f:2.67f);
        const float React=Beat(D,2.09f,2.52f,3.21f,3.94f);
        const float Turn=V.Now==Phase::Case ? .71f:V.Now==Phase::Tape ? .63f:.51f;
        F.Glance=-Turn*Read-.18f*(1.f-Read)*React;
        F.Pitch=-.56f*Read-.08f*Nod;
        F.Tension=(V.Now==Phase::Seal ? .19f:.58f)*Look;
        F.Brow=(V.Now==Phase::Seal ? .32f:-.48f)*Look;
        F.Squint=.22f*Read;
        if (V.Now==Phase::Seal) F.Smile=.14f*React;
        break;
    }
    case Phase::Miss:
        F.Glance=-.41f*Look;
        F.Pitch=-.33f*Look+.15f*Nod;
        F.Brow=-.61f*Look;F.Tension=.86f*Look;F.Squint=.36f*Nod;
        break;
    case Phase::Answer:
    {
        const float Ink=Beat(D,3.96f,4.37f,5.21f,5.78f)+(V.Pair() ? Beat(D,6.05f,6.44f,7.32f,7.93f):0.f);
        const float Meet=V.Pair() ? Beat(D,2.05f,2.57f,3.38f,4.01f):0.f;
        // Утюг зовёт друга со двора, показывает ему пустую строку.
        // На словах о простое у обоих разная реакция на оттиск и на штраф.
        const float Call=V.Pick==1 ? Beat(D,.08f,.35f,.64f,1.02f):0.f;
        const float PointDown=Beat(D,.64f,1.08f,1.37f,1.89f);
        F.Glance=S*(.49f*Ink+.86f*Meet+.16f*Look*(1.f-Ink-Meet)+.71f*Call+.43f*PointDown);
        F.Pitch=-.48f*Ink-(Talk ? .09f:.04f)*Nod-.37f*PointDown;
        F.Tension=(V.Pick==2 ? .71f:.32f)*Look;
        F.Brow=(V.Pick==3 && !I ? .55f:-.26f)*Look;
        F.Squint=(V.Pick==2 ? .23f:.08f)*Look;
        if (I==2)
        {
            F.Tension=(V.Stamped ? .17f:.76f)*Look;
            F.Brow=(V.Stamped ? .25f:-.53f)*Look;
            F.Squint=(V.Stamped ? .06f:.23f)*Look;
        }
        break;
    }
    case Phase::Review:
        F.Glance=S*(V.Pair() ? .81f:.24f)*Look;
        F.Pitch=-(V.Pair() ? .13f*Nod:.31f*Look);
        F.Brow=(V.Pair() ? .26f:-.36f)*Look;
        F.Tension=(V.Pair() ? .14f:.69f)*Look;
        if (V.Pair()) F.Smile=(Friend ? .28f:.19f)*Beat(T,.41f,.96f,1.31f,1.98f);
        break;
    default:break;
    }
    if (Talk) PosadkaFace::Say(F,V.Line(),T-.06f,1.82f);
    return F;
}

// Рука идёт над кромкой стола по дуге. Положение запястья задаётся
// в пространстве героя, вращение туловища не двигает указанный лист.
inline void Indicate(float* Bones,float Side,float W,bool Paper,bool Refuse)
{
    if (W<=0.f) return;
    using namespace PosadkaReunion::Gesture;
    const auto Chest=Get(Bones,2);
    const auto Ax=Axes::Read(Chest);
    const auto Local=[&](Vec Q)->Vec{return {Q.Dot(Ax.X),Q.Dot(Ax.Y),Q.Dot(Ax.Z)};};
    const Vec Start=Get(Bones,Side>0 ? 7:11).Point({Side*.1803f,.838f,-.005f});
    const Vec Peak{Side*.241f,1.27f,.14f};
    const Vec End=Paper ? Vec{Side*.305f,1.128f,.38f}:Refuse ?
        Vec{Side*.24f,1.37f,.30f}:Vec{Side*.196f,1.24f,.25f};
    const float A=1.f-W;
    const Vec Wrist=Start*(A*A)+Peak*(2.f*A*W)+End*(W*W);
    const Vec Tilt=Paper ? Vec{Side*.25f,-.34f,1.f}:Refuse ?
        Vec{0,.99f,.23f}:Vec{-Side*.22f,.22f,1.f};
    const Vec Tips=Vec{0,-1,0}*(A*A)+Vec{0,-.13f,1.f}*(2.f*A*W)+Tilt*(W*W);
    Reach(Bones,Side,Local(Wrist+Chest.Point({})*(-1)),Local(Tips),Local({1,0,0}),
        PosadkaFace::Ramp(W,0.f,.16f),-.57f+.37f*W);
}

inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    using PosadkaFace::Beat;
    const auto F=Face(V,Friend);
    const float T=LocalTime(V),Clock=float(std::fmod(V.Clock,1100.));
    const bool Talk=V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev);
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    auto& P=Layer.Posture;
    P.Focus=1.f;P.Pitch=F.Pitch;P.Turn=F.Glance*.93f;P.Shoulders=.24f*F.Glance;
    P.Lean+=(Friend ? -.024f:.019f)*Beat(T,.16f,.59f,.82f,1.69f);
    Layer.EyeYaw=std::clamp(.51f*F.Glance,-.24f,.24f);
    Layer.EyePitch=std::clamp(.38f*F.Pitch,-.22f,.08f);
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    PosadkaFirst::Bow(Bones,.028f-.23f*F.Pitch+.021f*F.Tension);
    const bool Paper=Friend && V.Now==Phase::Answer && !V.Part();
    const bool Refuse=V.Now==Phase::Miss || (V.Now==Phase::Case && V.Part());
    if (Paper || (Talk && (V.Now!=Phase::Read && V.Now!=Phase::Review)))
        Indicate(Bones,Friend ? 1.f:-1.f,Beat(T,.07f,.71f,1.11f,1.91f),Paper,Refuse);
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
