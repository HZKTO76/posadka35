// №49 «Без копии». Утюг у стола. Антон за камерой, пустое место
// Царёва появляется в первом общем плане и заполняется лишь по выбору игрока.
#pragma once
#include "PosadkaContractProps.h"
#include "PosadkaFirstPose.h"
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
    const auto Utug=[&](double K)
    {
        // Сохраняем место для подбородка, пока взгляд следует за строками.
        double Down=0.;
        if (V.Now==Phase::Answer)
            Down=!I ? Ease((V.T-.21)/.75)*(1.-Ease((V.T-1.31)/.68)):
                V.Pair() ? 1.:1.-Ease((V.T-5.34)/.81);
        else if (V.Now==Phase::Case || V.Now==Phase::Tape || V.Now==Phase::Seal)
            Down=1.-Ease((V.T-1.73)/.96);
        return Shot{{115.-K*12.,11.+K*3.,157.+K*4.},{7.,42.,160.-10.5*Down},48.,257};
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

// Точки на столе заданы в см UE, ориентиры скелета в локальных метрах.
inline PosadkaRig::Vec OnDesk(const Take& V,bool Friend,Prop Item)
{
    const auto M=Place(V,Item);
    return {.01f*(Where(Friend).Y-float(M.Y)),.01f*float(M.Z),.01f*float(M.X)};
}

struct Attention
{
    PosadkaRig::Vec Target{};
    float Weight=0;
};

inline Attention Focus(const Take& V,bool Friend,float Lead=0.f)
{
    using PosadkaFace::Beat;
    using PosadkaFace::Ramp;
    using PosadkaRig::Vec;
    const float D=float(V.T)+Lead;
    const auto At=[&](Prop Item){return OnDesk(V,Friend,Item);};
    const auto SlideTo=[](Vec A,Vec B,float W){return A*(1.f-W)+B*W;};
    // Два актёра на расстоянии 102 см. При повороте глаза партнёра
    // оказываются ближе оси плеч на 12–14 см.
    const Vec Eyes{Friend ? .88f:-.89f,Friend ? 1.655f:1.648f,Friend ? .052f:.074f};
    switch (V.Now)
    {
    case Phase::Read:
        return {SlideTo(At(Form),At(Slip),Ramp(D,1.65f,2.28f)),Beat(D,.01f,.72f,2.92f,3.87f)};
    case Phase::Case:case Phase::Tape:case Phase::Seal:
        return {At(V.Now==Phase::Case ? Disc:V.Now==Phase::Tape ? Phone:Ink),Beat(D,.01f,.78f,1.73f,2.69f)};
    case Phase::Stamp:return {At(Ink),Beat(D,.02f,.76f,3.08f,3.96f)};
    case Phase::Answer:
        if (!V.Part()) return {At(FirstSign),Beat(D,.27f,.98f,1.33f,1.98f)};
        if (!V.Pair()) return {At(FirstSign),Beat(D,3.72f,4.54f,5.34f,6.15f)};
        // Царёв сначала слушает Утюга, потом первым читает договор.
        // Вторую строку показывает взглядом Утюг.
        {
            const float First=Ramp(D,Friend ? 3.58f:3.4f,Friend ? 4.58f:4.42f);
            const float Second=Ramp(D,Friend ? 5.5f:5.76f,Friend ? 6.34f:6.63f);
            return {SlideTo(SlideTo(Eyes,At(FirstSign),First),At(SecondSign),Second),
                    Beat(D,Friend ? 2.12f:2.f,Friend ? 2.9f:2.75f,7.4f,8.35f)};
        }
    case Phase::Review:
        if (V.Pair()) return {Eyes,Beat(D,0.f,.82f,1.28f,1.99f)};
        break;
    default:break;
    }
    return {};
}

inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    PosadkaFace::Cue F;
    if (!Friend && !V.Pair()) return F;
    const bool Talk=V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev);
    const float T=LocalTime(V),D=float(V.T);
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
        F.Glance=-.18f*(1.f-Read)*React;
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
        // Утюг зовёт друга со двора, показывает ему пустую строку.
        const float Call=V.Pick==1 ? Beat(D,.04f,.47f,.57f,1.04f):0.f;
        F.Glance=(Friend ? -1.f:1.f)*(.10f*Look+.63f*Call);
        F.Pitch=-(Talk ? .09f:.04f)*Nod;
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
        F.Glance=V.Pair() ? 0.f:-.24f*Look;
        F.Pitch=-(V.Pair() ? .13f*Nod:.31f*Look);
        F.Brow=(V.Pair() ? .26f:-.36f)*Look;
        F.Tension=(V.Pair() ? .14f:.69f)*Look;
        if (V.Pair()) F.Smile=(Friend ? .28f:.19f)*Beat(T,.41f,.96f,1.31f,1.98f);
        break;
    default:break;
    }
    const auto A=Focus(V,Friend);
    if (A.Weight>0.f)
    {
        const auto M=A.Target;
        F.Glance+=(-.76f*std::atan2(M.X,M.Z)-F.Glance)*A.Weight;
        F.Pitch+=(.72f*std::atan2(M.Y-1.646f,std::hypot(M.X,M.Z))-F.Pitch)*A.Weight;
        // Неглубокий кивок сначала у говорящего, затем ответ напарника.
        if (V.Pair() && (V.Now==Phase::Review || V.Part()==1))
            F.Pitch-=.051f*Beat(T-(Friend ? .34f:0.f),.57f,.81f,.87f,1.19f);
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

// Взгляд опережает поворот головы. Каждый глаз доворачивается вокруг
// собственного центра уже после дыхания, наклона корпуса и работы шеи.
inline void Watch(const Take& V,bool Friend,const PosadkaRig::Model& Rig,float* Bones)
{
    using namespace PosadkaReunion::Gesture;
    const auto G=Focus(V,Friend,.08f);
    if (G.Weight<=0.f) return;
    const auto H=Get(Bones,4);
    const auto A=Axes::Read(H);
    for (int I=0;I<2;++I)
    {
        const Vec C=Rig.Centers[I],D=G.Target+H.Point(C)*(-1.f);
        const float X=D.Dot(A.X),Y=D.Dot(A.Y),Z=D.Dot(A.Z);
        const float Yaw=std::clamp(std::atan2(X,Z),-.34f,.34f);
        const float Pitch=std::clamp(std::atan2(Y,std::hypot(X,Z)),-.36f,.21f);
        const float Cy=std::cos(Yaw),Sy=std::sin(Yaw),Cp=std::cos(Pitch),Sp=std::sin(Pitch);
        const Axes Aim{{Cy,0,-Sy},{-Sy*Sp,Cp,-Cy*Sp},{Sy*Cp,Sp,Cy*Cp}};
        Aim.BlendFrom(Axes::Read(Get(Bones,25+I)),G.Weight).Put(Bones,25+I,C,C);
    }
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
    if (Paper)
    {
        const float W=Beat(T,.04f,.89f,1.34f,1.98f);
        const float Hover=1.f-Beat(T,.59f,1.f,1.32f,1.76f);
        const float Arc=4.f*W*(1.f-W);
        // Поднимаем палец до кромки и сохраняем зазор над чернилами.
        auto Tip=OnDesk(V,true,FirstSign);
        Tip.Y+=.002f+.055f*Hover+.24f*Arc;
        Tip.Z-=.235f*Arc;
        PosadkaFirst::TouchPadIK(Bones,W,Tip);
    }
    else if (Talk && V.Now!=Phase::Read && V.Now!=Phase::Review)
        Indicate(Bones,Friend ? 1.f:-1.f,Beat(T,.07f,.71f,1.11f,1.91f),false,Refuse);
    Layer.Gaze(Rig,Bones,2.f);
    Watch(V,Friend,Rig,Bones);
    return Layer.Closed;
}
}
