// №45. Вкладка бардачка снята отдельно, кузов на общем плане остаётся на своём месте.
#pragma once
#include "PosadkaSpareRun.h"
#include "PosadkaLetterStage.h"
#include "PosadkaStrut.h"

namespace PosadkaSpare
{
using PosadkaMothersYard::Ease;
using PosadkaFirst::Point;
using PosadkaFirst::Mark;
using PosadkaFirst::Shot;
enum Piece {Yard,Desk,Ring,Blue,Coin,Recorder,Book,Glove,Total};
inline Mark Where(bool Friend){return {0.f,Friend ? 37.f:-37.f,0.f,0.f};}
inline constexpr int CarParts=9;
inline constexpr int DisplayIndex(int J){return J<5 ? J:J+5;}
inline Mark Car(int J,const Point* Local=nullptr)
{
    if (Local) return {float(150.+Local->X),float(-233.+Local->Y),float(Local->Z),0.f};
    if (!J) return {150.f,-233.f,.4f,0.f};
    const auto H=PosadkaDamage::StockHub(3,(J-1)%4);
    return {float(150.+H.X),float(-233.+H.Y),28.48f,0.f};
}
inline constexpr double Top=100.04;
struct Placement {Point P;double Yaw=0.,Pitch=0.;};
inline bool Inside(const Take& V)
{
    return V.Now==Phase::Hand && V.Pick==2 && V.T>=.65-1.e-6 && V.T<3.4-1.e-6;
}
inline bool Show(const Take& V,int I)
{
    if (I==Ring) return !V.Step || (V.Now==Phase::Return && V.T<1.5-1.e-6);
    if (I==Glove) return Inside(V);
    if (I==Blue && V.Pick==2) return Inside(V) || (V.Now==Phase::Hand && V.T<.65-1.e-6);
    return I>=0 && I<Total;
}
inline Placement Penny(double T)
{
    // Бросок снят с 12 см. До удара — свободное падение, затем два отскока
    // и ускоряющаяся прецессия. Высоту центра задаёт край наклонного диска.
    const double D=T-Take::Hit;
    const double U=std::clamp(D/(.001*Foley::SpinEndMs-Take::Hit),0.,1.);
    const double Theta=1.15*(1.-U)*(1.-U);
    const double A=19.*U+40.*U*U;
    const double R=.72*(1.-U);
    const double Fall=std::clamp(D+.156,0.,.156);
    const double Lift=490.5*(.156*.156-Fall*Fall)+
        (D>=0. && D<.076 ? 490.5*D*(.076-D):D>=.076 && D<.106 ? 490.5*(D-.076)*(.106-D):0.);
    return {{44.+R*std::cos(A),R*std::sin(A),Top+Lift+1.255*std::sin(Theta)},A*57.29578,Theta*57.29578};
}
inline Placement PiecePosition(const Take& V,int I)
{
    const double Stop=.001*Foley::CueMs(V.Sound());
    switch (I)
    {
    case Ring:
    {
        const double U=V.Now==Phase::Return ? Ease((V.T-.5)/(Stop-.5)):0.;
        return {{44.+24.*U,37.,Top},9.*U};
    }
    case Blue:
        if (Inside(V))
        {
            const double Q=Ease((V.T-1.34)/(Stop-1.34));
            return {{1200.-5.*(1.-Q),0.,7.*(1.-Q)},-8.*(1.-Q)};
        }
        if (V.Pick==1)
        {
            const double Q=V.Now==Phase::Hand ? Ease((V.T-.8)/(Stop-.8)):1.;
            const double Y=16.-53.*Q;
            return {{44.-6.*(1.-Ease((std::abs(Y)-10.)/6.)),Y,Top},-4.*Q};
        }
        if (V.Pick==3)
        {
            const double Q=V.Now==Phase::Hand ? Ease((V.T-1.86)/(Stop-1.86)):1.;
            return {{44.+7.*Q,16.+53.*Q,Top+1.2*Q+25.*Q*(1.-Q)}};
        }
        return {{44.,16.,Top}};
    case Coin:
        if (V.Now==Phase::Roll) return Penny(V.T);
        if (V.Recorded()) return Penny(3.);
        return {{44.,0.,Top}};
    case Recorder:return {{43.,-62.,Top}};
    case Book:return {{55.,69.,Top}};
    case Glove:return {{1200.,0.,0.}};
    default:return {};
    }
}
inline Shot Camera(const Take& V)
{
    const double T=V.T-2.*V.Part(),U=Ease(T*.5);
    const Shot Friend{{103.-6.*U,9.,164.},{0.,37.,160.},49.,225};
    const Shot Writer{{103.-6.*U,-8.,166.},{0.,-37.,161.},49.,226};
    const Shot Both{{171.,-20.,162.},{0.,0.,139.},61.,227};
    const Shot Table{{36.,0.,171.},{44.,6.,100.},75.,228};
    const Shot PennyTop{{36.+U,0.,120.},{44.,0.,100.},22.,231};
    const Shot Mic{{37.,-62.,136.},{43.,-62.,102.},36.,232};
    switch (V.Now)
    {
    case Phase::Arrival:
        if (!V.Part()) return {{382.-24.*U,115.,185.},{68.,-87.,115.},69.,224};
        return V.Part()==1 ? Friend:Writer;
    case Phase::Table:case Phase::Offer:return Table;
    case Phase::Inspect:
        if (V.Item==1) return {{39.+U,13.,139.},{44.,14.,101.},39.,229};
        if (V.Item==2) return {{39.+U,37.,143.},{44.,37.,101.},56.,230};
        return PennyTop;
    case Phase::Return:return !V.Part() ? Friend:Writer;
    case Phase::Roll:
        if (V.T<.78-1.e-6) return Friend;
        if (V.T<1.31-1.e-6) return {{31.,-2.,115.},{44.,0.,101.7},39.,233};
        if (V.T<2.91-1.e-6) return {{36.,0.,120.},{44.,0.,100.},22.,231};
        return Mic;
    case Phase::Miss:return Writer;
    case Phase::Listen:return V.Part() ? Friend:Writer;
    case Phase::Choose:case Phase::Review:return Both;
    case Phase::Hand:
        if (Inside(V))
        {
            if (V.T<1.94) return {{1147.,-8.,29.},{1206.,0.,5.},52.,234};
            return {{1175.,-4.,17.},{1200.,0.,0.},40.,235};
        }
        if (V.Pick==3 && V.Part()==1 && V.T>=2.4-1.e-6)
            return {{34.,69.,146.-3.*U},{56.,69.,102.},53.,236};
        if (V.Pick==1 && V.T>=1.60-1.e-6 && V.T<2.8-1.e-6)
            return {{40.,-39.,136.},{44.,-37.,101.},44.,237};
        return V.Part()==1 ? Writer:Friend;
    case Phase::Exit:return V.Part() ? Writer:Both;
    default:return Both;
    }
}
inline float LocalTime(const Take& V){return float(V.T-2.*V.Part());}
inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    PosadkaFace::Cue F;
    const float T=LocalTime(V);
    const bool Keys=V.Now==Phase::Table || V.Now==Phase::Inspect || V.Now==Phase::Roll ||
        V.Now==Phase::Return || (V.Now==Phase::Hand && !V.Part());
    const bool Reply=V.Now==Phase::Listen || (V.Now==Phase::Hand && V.Part()>0) || V.Now==Phase::Exit;
    const float Look=Beat(T,.12f,.36f,.92f,1.66f);
    F.Glance=(Friend ? -.46f:.43f)*(Keys ? .32f:Reply ? 1.f:.56f+.29f*Look);
    F.Pitch=Keys ? -.43f-.07f*Look:V.Pick==2 ? -.17f:-.04f-.073f*Look;
    F.Brow=Look*(V.Jammed ? -.48f:Reply ? .35f:.52f);
    F.Tension=V.Jammed || V.Pick==2 ? .71f:Reply ? .19f:Friend ? .60f:.32f;
    F.Squint=.025f+(V.Jammed ? .17f:.095f)*Look;
    if (Reply && V.Pick!=2 && !V.Jammed) F.Smile=Look*(Friend ? .31f:.23f);
    if (V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev))
        PosadkaFace::Say(F,V.Line(),T-.055f,1.88f);
    return F;
}
inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0;
    const float Clock=float(std::fmod(V.Clock,1100.)),T=LocalTime(V);
    const auto F=Face(V,Friend);
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    auto& P=Layer.Posture;
    P.Focus=1;P.Pitch=F.Pitch;P.Turn=F.Glance;
    const bool Give=Friend && (V.Now==Phase::Return || (V.Now==Phase::Hand && !V.Part()));
    P.Lean+=Give ? .13f*PosadkaFace::Beat(T,.14f,.57f,1.46f,1.95f):
        .032f*PosadkaFace::Beat(T,.09f,.39f,.71f,1.12f);
    Layer.EyeYaw=F.Glance;Layer.EyePitch=F.Pitch;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    PosadkaFirst::Bow(Bones,.038f-.18f*F.Pitch);
    using namespace PosadkaReunion::Gesture;
    const bool Tap=Give || (V.Now==Phase::Roll && Friend && !V.Part());
    const bool Talk=V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev);
    if (Tap || (Talk && V.Now!=Phase::Inspect && V.Now!=Phase::Exit))
    {
        const auto Chest=Get(Bones,2);
        const auto Ax=Axes::Read(Chest);
        const auto Local=[&](Vec Q)->Vec{return {Q.Dot(Ax.X),Q.Dot(Ax.Y),Q.Dot(Ax.Z)};};
        const float Side=Friend ? 1.f:-1.f;
        const auto Rest=Get(Bones,Friend ? 7:11).Point({Side*.1803f,.838f,-.005f});
        const float W=Tap ? PosadkaFace::Beat(T,.09f,.55f,Give ? 1.35f:.78f,1.82f):
            PosadkaFace::Beat(T,.13f,.45f,.94f,1.51f);
        const float Up=float(Ease(W/.49f)),U=float(Ease((W-.49f)/.51f));
        const Vec Via{Side*.218f,1.285f,.126f};
        const Vec Wrist=Tap ? Vec{Side*.055f,1.15f,.292f}:Vec{Side*.19f,1.32f,.217f};
        const auto Q=Rest*(1.f-Up)+Via*(Up-U)+Wrist*U;
        Reach(Bones,Side,Local(Q+Chest.Point({})*(-1)),Local({0,-1.f+.85f*Up,Up}),Local({1,0,0}),
            float(Ease(W/.13f)),-.56f+.74f*U);
    }
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
