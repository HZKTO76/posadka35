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
        // Склейка до касания. Камера сопровождает движение, сохраняя
        // в кадре и скобу, и место назначения. Проход непрерывен через Part().
        if (V.Pick==1 && V.T>=.48-1.e-6 && V.T<2.8-1.e-6)
        {
            const double Y=7.-35.*Ease((V.T-.61)/1.18);
            return {{79.,Y,139.},{43.,Y,102.},51.,237};
        }
        if (V.Pick==3 && V.T>=1.44-1.e-6 && V.T<4.-1.e-6)
        {
            const double Y=25.+35.*Ease((V.T-1.67)/.92);
            return {{83.,Y,144.},{47.,Y,104.},51.,236};
        }
        return V.Part()==1 ? Writer:Friend;
    case Phase::Exit:return V.Part() ? Writer:Both;
    default:return Both;
    }
}
inline float LocalTime(const Take& V){return float(V.T-2.*V.Part());}
// От решения до отъезда следим за предметом, затем за собеседником.
// Часы непрерывны внутри фазы, смена реплики не сбрасывает поворот.
struct Attention
{
    float Object=0,Partner=0;
};
inline Attention Follow(const Take& V,bool Friend,float Lead=0)
{
    using PosadkaFace::Beat;
    const float T=float(V.T)+Lead;
    if (V.Now==Phase::Exit)
        return {0,Friend ? Beat(T,.18f,.92f,1.93f,2.91f):Beat(T,.28f,1.f,2.32f,3.46f)};
    if (V.Now!=Phase::Hand) return {};
    if (V.Pick==2)
        return {Beat(T,.09f,.94f,2.18f,3.95f),Beat(T,2.18f,3.95f,4.85f,5.91f)};
    const float Start=V.Pick==3 ? 3.11f:Friend ? 1.47f:2.47f;
    const float End=V.Pick==3 ? 4.21f:Friend ? 2.57f:3.58f;
    return {Beat(T,.06f,.72f,Start,End),Beat(T,Start,End,Friend ? 5.13f:4.83f,5.97f)};
}
inline Point Interest(const Take& V)
{
    // Вставку бардачка снимают в отдельной системе координат.
    // Оба героя во дворе смотрят на Читырку, стоящую у стола.
    if (V.Pick==2) return {150.,-233.,109.};
    return PiecePosition(V,Blue).P;
}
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
    if (V.Now==Phase::Hand || V.Now==Phase::Exit)
    {
        const auto A=Follow(V,Friend);
        const float Side=Friend ? -1.f:1.f;
        const auto Q=Interest(V);
        const float X=float(Q.X)-18.f,Y=float(Q.Y)-Where(Friend).Y;
        const float Down=std::atan2(float(Q.Z)-157.f,std::hypot(X,Y));
        const float Rest=1.f-A.Object-A.Partner;
        F.Glance=Rest*.25f*Side+A.Object*.82f*std::atan2(Y,X)+1.35f*Side*A.Partner;
        F.Pitch=Rest*(-.08f)+A.Object*std::max(-.76f,.735f*Down)+.024f*A.Partner;
        if (V.Now==Phase::Hand)
        {
            // Царёв сперва узнаёт свой ключ. При отказе копию оставляют
            // в машине, а улыбка уступает недоверчивому взгляду.
            const float React=Beat(float(V.T),1.76f,2.37f,3.03f,3.92f);
            F.Brow=(Friend ? .19f*Look:(V.Pick==2 ? -.48f:.54f)*React);
            F.Smile=V.Pick==2 || V.Jammed ? 0.f:A.Partner*(Friend ? .23f:.15f);
            F.Tension=V.Pick==2 || V.Jammed ? .71f:.46f-.29f*A.Partner;
        }
        else if (!Friend) F.Pitch-=.066f*Beat(float(V.T),1.61f,1.92f,2.06f,2.46f);
    }
    if (V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev))
        PosadkaFace::Say(F,V.Line(),T-.055f,1.88f);
    return F;
}
// Указательный палец на поперечной скобе бирки. Утюг даёт ключу
// начальный толчок и отпускает до того, как связка выйдет за радиус руки.
inline void Push(const Take& V,float* Bones)
{
    if (V.Pick!=1 && V.Pick!=3) return;
    using namespace PosadkaReunion::Gesture;
    const float T=float(V.T),Start=V.Pick==1 ? .8f:1.86f;
    const float Hold=V.Pick==1 ? 1.085f:1.945f;
    const float Lift=Window(T,Start-.8f,Start-.26f,Hold+.41f,Hold+1.08f);
    if (Lift<=0.f) return;
    const float Touch=Window(T,Start-.42f,Start-.08f,Hold+.025f,Hold+.47f);
    const auto Chest=Get(Bones,2);
    const auto Base=Axes::Read(Chest);
    const auto Local=[&](Vec Q)->Vec{return {Q.Dot(Base.X),Q.Dot(Base.Y),Q.Dot(Base.Z)};};
    const auto Rest=Get(Bones,7).Point({.1803f,.838f,-.005f});
    const Vec Via{.187f,1.231f,.076f};
    const Vec Wrist=Rest*(1.f-Lift)+Via*Lift;
    Reach(Bones,1.f,Local(Wrist+Chest.Point({})*(-1.f)),Local({0,-1.f+.72f*Lift,Lift}),Local({1,0,0}),
          float(Ease(Lift/.13f)),-.56f+.61f*Lift);
    if (Touch<=0.f) return;
    const float Press=Window(T,Start-.37f,Start-.07f,Hold,Hold+.28f);
    auto Sample=V;
    Sample.T=std::min(Sample.T,double(Hold)+.06);
    const auto Tag=PiecePosition(Sample,Blue);
    const double A=.01745329252*Tag.Yaw;
    const float X=float(Tag.P.X+2.9*std::sin(A));
    const float Y=float(Tag.P.Y-2.9*std::cos(A));
    const float Z=float(PiecePosition(V,Blue).P.Z+1.493);
    PosadkaFirst::TouchPadIK(Bones,Touch,PosadkaFirst::Local(Where(true),
        {34.f+Press*(X-34.f),16.f+Press*(Y-16.f),120.f+Press*(Z-120.f)}));
}
// После наклона корпуса уточняем направление каждого глаза в осях
// подвижной головы. Вес взгляда нарастает раньше поворота шеи.
inline void Fixation(const Take& V,bool Friend,const PosadkaRig::Model& Rig,float* Bones)
{
    using namespace PosadkaReunion::Gesture;
    const auto A=Follow(V,Friend,.127f);
    const float W=A.Object+A.Partner;
    if (!(W>0)) return;
    const auto K=Interest(V);
    const Vec Object=PosadkaFirst::Local(Where(Friend),{float(K.X),float(K.Y),float(K.Z)});
    const Vec Other=PosadkaFirst::Local(Where(Friend),{6.f,Friend ? -26.f:26.f,165.f});
    const auto H=Get(Bones,4);
    Vec Target=A.Object>0 ? Object:Other;
    if (A.Object>0 && A.Partner>0)
    {
        const Vec Centre=H.Point((Rig.Centers[0]+Rig.Centers[1])*.5f);
        const Vec From=Object+Centre*(-1.f),To=Other+Centre*(-1.f);
        const float Arc=std::acos(std::clamp(From.Unit().Dot(To.Unit()),-1.f,1.f));
        const float Distance=std::sqrt(From.Size2())*A.Object+std::sqrt(To.Size2())*A.Partner;
        const Vec Sight=From.Unit()*std::sin(A.Object*Arc)+To.Unit()*std::sin(A.Partner*Arc);
        Target=Centre+Sight.Unit()*Distance;
    }
    const auto B=Axes::Read(H);
    for (int I=0;I<2;++I)
    {
        const Vec C=Rig.Centers[I],D=Target+H.Point(C)*(-1.f);
        const float X=D.Dot(B.X),Y=D.Dot(B.Y),Z=D.Dot(B.Z);
        const float Yaw=std::clamp(std::atan2(X,Z),-.29f,.29f);
        const float Pitch=std::clamp(std::atan2(Y,std::hypot(X,Z)),-.33f,.19f);
        const float Cy=std::cos(Yaw),Sy=std::sin(Yaw),Cp=std::cos(Pitch),Sp=std::sin(Pitch);
        const Axes Aim{{Cy,0,-Sy},{-Sy*Sp,Cp,-Cy*Sp},{Sy*Cp,Sp,Cy*Cp}};
        Aim.BlendFrom(Axes::Read(Get(Bones,25+I)),W).Put(Bones,25+I,C,C);
    }
}
inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0;
    const float Clock=float(std::fmod(V.Clock,1100.)),T=LocalTime(V);
    const auto F=Face(V,Friend);
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    auto& P=Layer.Posture;
    const bool Decision=V.Now==Phase::Hand || V.Now==Phase::Exit;
    if (Decision) P.Shoulders=.27f*F.Glance;
    P.Focus=1;P.Pitch=F.Pitch;P.Turn=F.Glance-P.Shoulders;
    const bool Give=Friend && V.Now==Phase::Return;
    P.Lean+=Give ? .13f*PosadkaFace::Beat(T,.14f,.57f,1.46f,1.95f):
        .032f*PosadkaFace::Beat(T,.09f,.39f,.71f,1.12f);
    Layer.ShotEyes(F.Glance,F.Pitch);
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    PosadkaFirst::Bow(Bones,.038f-.18f*F.Pitch);
    using namespace PosadkaReunion::Gesture;
    const bool Tap=Give || (V.Now==Phase::Roll && Friend && !V.Part());
    const bool Talk=V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev);
    if (V.Now==Phase::Hand)
    {
        if (Friend) Push(V,Bones);
    }
    else if (Tap || (Talk && V.Now!=Phase::Inspect && V.Now!=Phase::Exit))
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
    if (Decision) Fixation(V,Friend,Rig,Bones);
    return Layer.Closed;
}
}
