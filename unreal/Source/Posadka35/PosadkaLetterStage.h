// №42. Калитка, разговор во дворе, письмо. См UE.
#pragma once
#include "PosadkaLetterRun.h"
#include "PosadkaStepsPose.h"
#include "PosadkaFirstCamera.h"

namespace PosadkaMothersYard
{
using PosadkaFirst::Mark;
using PosadkaFirst::Point;
using PosadkaFirst::Shot;
enum Piece {Yard,Table,Leaf,Axle,Mail,Spare,Stamp,Total};
inline Mark Where(bool Friend){return {0.f,Friend ? 55.f:-69.f,0.f,0.f};}
inline double Ease(double U){U=std::clamp(U,0.,1.);return U*U*(3.-2.*U);}
inline double Motion(const Take& V)
{
    return V.Hit ? Ease((V.T-V.Pressed-.23)/.24):0.;
}
inline double Height(const Take& V){return 4.2*((V.Done ? 1.:Motion(V))-1.);}
inline double Drive(const Take& V){return V.Done==2 ? 1.:V.Now==Phase::Pin ? Motion(V):0.;}
inline double Swing(const Take& V)
{
    const double Open=V.Now==Phase::Open ? 1.-Ease(V.T/1.31):V.Done<2 ? 1.:0.;
    return -13.*Open;
}
inline bool Show(const Take& V,int I)
{
    if (I==Spare) return (V.Now==Phase::Key && V.T>=.76) || V.Now==Phase::Leave || V.Now==Phase::Review;
    if (I==Stamp) return V.Fire && V.Pick==3;
    return I>=0 && I<Total;
}
inline Point PiecePosition(const Take& V,int I)
{
    if (I==Leaf) return {36.,34.,Height(V)};
    if (I==Axle) return {36.,34.,114.2-5.8*Drive(V)};
    if (I==Mail || I==Stamp) return {47.,-18.,100.05};
    if (I==Spare) return {44.,-42.,100.06};
    return {};
}
inline Shot Portrait(bool Friend,double T)
{
    const double D=Ease(T/2.);
    return Friend ? Shot{{116.-10.*D,5.,163.+3.*D},{0.,55.,160.},49.,194}:
        Shot{{122.-12.*D,-20.,164.},{0.,-69.,161.},49.,195};
}
inline Shot Camera(const Take& V)
{
    const double T=V.T,U=Ease(T/2.);
    switch (V.Now)
    {
    case Phase::Arrival:return !V.Part() ? Shot{{335.-U*33.,-104.+U*47.,190.},{-107.,-2.,129.},64.,193}:Portrait(true,T-2.);
    case Phase::Lift:return {{4.,102.,104.},{31.,67.,96.+Height(V)},57.,196};
    case Phase::Pin:return {{8.,-4.,127.},{35.,34.,115.},60.,197};
    case Phase::Miss:return {{-95.,-29.,153.},{-220.,0.,124.},57.,198};
    case Phase::Open:return !V.Part() ? Shot{{261.,-106.,185.},{34.,22.,129.},66.,199}:Portrait(true,T-1.6);
    case Phase::Ask:return {{-72.-U*9.,-50.,137.},{-220.,0.,133.},56.,200};
    case Phase::Talk:
        if (V.Pick==3 && !V.Part()) return {{21.,-23.,146.-5.*U},{47.,-18.,100.},59.,201};
        if (V.Speaker()==Voice::Mother)
            return {{21.,-22.,139.},{47.,-18.,100.},59.,201};
        return Portrait(true,V.Pick==3 ? .5*(T-2.):T-2.*V.Part());
    case Phase::Key:
        if (T<.76) return Portrait(true,V.Pick==3 ? T:2.+T);
        if (!V.Part()) return {{12.,-31.,143.},{44.,-32.,100.},61.,202};
        return Portrait(V.Speaker()!=Voice::Tsarev,T-2.);
    case Phase::Leave:
        if (V.Part()) return Portrait(false,T-1.6);
        return Portrait(true,V.Fire && V.Pick==3 ? T:2.+T);
    default:return {{257.,-75.,169.},{-38.,-4.,132.},60.,203};
    }
}
inline float LocalTime(const Take& V)
{
    return float(V.T-V.Part()*((V.Now==Phase::Open || V.Now==Phase::Leave) ? 1.6:2.));
}
// Глазами ищут опору раньше, чем разворачиваются плечи. Время всего
// разговора, а не отдельной строки — обещание разбито на две реплики.
struct Attention
{
    float Paper=0,Partner=0;
};
inline Attention Look(const Take& V,bool Friend,float Lead=0)
{
    using PosadkaFace::Beat;
    const float T=float(V.T)+Lead;
    if (V.Now==Phase::Talk)
    {
        if (V.Pick==3)
            return {Friend ? Beat(T,.79f,1.72f,4.08f,4.98f):Beat(T,.23f,.9f,2.16f,3.23f),
                    Friend ? Beat(T,4.08f,4.98f,5.52f,6.36f):Beat(T,2.16f,3.23f,5.76f,6.73f)};
        // После признания Утюг отвёл взгляд. При отговорке про вахту
        // обоих к конверту возвращает вопрос про штамп колонии.
        if (V.Pick==2)
            return {Friend ? Beat(T,2.71f,3.57f,4.42f,5.42f):Beat(T,2.32f,3.01f,3.89f,4.71f),0};
        return {Friend ? Beat(T,3.22f,4.22f,4.86f,5.81f):0.f,Friend ? 0.f:Beat(T,.5f,1.37f,3.53f,4.93f)};
    }
    if (V.Now==Phase::Key && V.Fire && V.Pick==3)
        return {Friend ? Beat(T,2.26f,3.04f,3.23f,3.94f):Beat(T,.92f,1.77f,2.77f,3.82f),0};
    if (V.Now==Phase::Leave)
        return {0,Friend ? Beat(T,1.37f,1.98f,2.37f,3.1f):Beat(T,.69f,1.48f,2.23f,3.12f)};
    return {};
}
inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    const bool Talk=V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev);
    const float T=LocalTime(V);
    const auto Focus=Look(V,Friend);
    const bool Short=V.Now==Phase::Open || V.Now==Phase::Leave;
    const float Hesitate=Beat(T,.04f,.43f,Short ? .9f:1.08f,Short ? 1.54f:1.94f);
    PosadkaFace::Cue F;
    F.Glance=(Friend ? -.62f:.51f)*(V.Fixing() ? .22f:.57f+.29f*Hesitate);
    F.Pitch=V.Fixing() ? -.49f:-.035f-.115f*Hesitate;
    F.Brow=(V.Now==Phase::Ask || V.Now==Phase::Key ? .58f:V.Now==Phase::Miss ? -.61f:.19f)*Hesitate;
    F.Tension=V.Fixing() ? .72f:V.Now==Phase::Talk ? (V.Pick==2 ? .92f:.75f):Friend && V.Now!=Phase::Open ? .54f:.1f;
    F.Squint=.1f+.13f*Hesitate;
    if (V.Now==Phase::Talk || V.Now==Phase::Key || V.Now==Phase::Leave)
    {
        const float Aside=1.f-Focus.Paper-Focus.Partner;
        const float Nod=Beat(float(V.T),4.23f,4.57f,4.63f,5.16f);
        F.Glance=Aside*F.Glance+(Friend ? -1.f:1.f)*((Friend ? .93f:.81f)*Focus.Paper+1.34f*Focus.Partner);
        F.Pitch=Aside*F.Pitch-(Friend ? .46f:.57f)*Focus.Paper+.04f*Focus.Partner;
        F.Brow+=.34f*Focus.Partner-.32f*Focus.Paper;
        F.Squint+=.11f*Focus.Paper;
        if (V.Now==Phase::Leave)
        {
            // У калитки уже договорились. Вместо взмаха на каждой
            // короткой строке Царёв отвечает на кивок друга.
            const float End=float(V.T);
            F.Pitch-=Friend ? .074f*Beat(End,.31f,.63f,.74f,1.22f):.09f*Beat(End,1.62f,1.93f,2.02f,2.44f);
        }
        if (V.Now==Phase::Talk)
        {
            const float Quiet=Beat(float(V.T),0.f,.46f,V.Pick==3 ? 6.23f:4.8f,V.Pick==3 ? 7.88f:5.91f);
            F.Tension=(Friend ? .54f:.1f)+Quiet*(Friend && V.Pick==2 ? .38f:.19f);
            F.Downturn=Friend ? (V.Pick==1 ? .54f:.27f)*Quiet:0.f;
            if (!Friend && V.Pick==3) F.Pitch-=.087f*Nod;
        }
    }
    if (V.Now==Phase::Open) F.Smile=(Friend ? .27f:.4f)*Beat(float(V.T),.3f,.85f,1.49f,2.96f);
    if (Talk) PosadkaFace::Say(F,V.Line(),T-.04f,Short ? 1.52f:1.9f);
    return F;
}
// Доводка зрачков в локальном пространстве головы после наклона корпуса.
// Конверт близко, поэтому расчёт отдельно для каждого глаза с учётом его центра.
inline void Fixation(const Take& V,bool Friend,const PosadkaRig::Model& Rig,float* Bones)
{
    using namespace PosadkaReunion::Gesture;
    const auto A=Look(V,Friend,.145f);
    if (!(A.Paper+A.Partner>0)) return;
    const auto Offset=[&](Point Target)
    {
        return Vec{.01f*float(Where(Friend).Y-Target.Y),.01f*float(Target.Z),.01f*float(Target.X)};
    };
    const Vec Goal=(Offset(PiecePosition(V,Mail))*A.Paper+Offset({7.,Where(!Friend).Y,164.})*A.Partner)*
                   (1.f/(A.Paper+A.Partner));
    const auto Head=Get(Bones,4);
    const auto Base=Axes::Read(Head);
    for (int I=0;I<2;++I)
    {
        const Vec C=Rig.Centers[I],D=Goal+Head.Point(C)*(-1.f);
        const float X=D.Dot(Base.X),Y=D.Dot(Base.Y),Z=D.Dot(Base.Z);
        const float Yaw=std::clamp(std::atan2(X,Z),-.28f,.28f);
        const float Up=std::clamp(std::atan2(Y,std::hypot(X,Z)),-.23f,.17f);
        const float Cy=std::cos(Yaw),Sy=std::sin(Yaw),Cu=std::cos(Up),Su=std::sin(Up);
        const Axes Aim{{Cy,0,-Sy},{-Sy*Su,Cu,-Cy*Su},{Sy*Cu,Su,Cy*Cu}};
        Aim.BlendFrom(Axes::Read(Get(Bones,25+I)),A.Paper+A.Partner).Put(Bones,25+I,C,C);
    }
}
// Утюг удерживает ладонь у груди от «Мам» до «сам поправлю».
// Царёв даёт ему договорить и отмечает номер только при сохранённом чеке.
inline void Conversation(const Take& V,bool Friend,float* Bones)
{
    using namespace PosadkaReunion::Gesture;
    const float T=float(V.T);
    if (V.Now==Phase::Key && !Friend && V.Fire && V.Pick==3)
    {
        // Сначала поднять кисть выше края столешницы, затем потянуться над письмом.
        const float Lift=Window(T,1.58f,2.36f,3.08f,3.98f);
        const float ShowNumber=Window(T,2.16f,2.66f,2.86f,3.34f);
        const auto Chest=Get(Bones,2);
        const auto Ax=Axes::Read(Chest);
        const auto Local=[&](Vec Q)->Vec{return {Q.Dot(Ax.X),Q.Dot(Ax.Y),Q.Dot(Ax.Z)};};
        const auto Rest=Get(Bones,11).Point({-.1803f,.838f,-.005f});
        const Vec Up{-.192f,1.27f,.105f},MarkOnPaper{-.235f,1.18f,.283f};
        const auto Wrist=Rest*(1.f-Lift)+Up*(Lift-ShowNumber)+MarkOnPaper*ShowNumber;
        const Vec Aim{-.55f*ShowNumber,-1.f+1.22f*Lift-.51f*ShowNumber,Lift};
        Reach(Bones,-1.f,Local(Wrist+Chest.Point({})*(-1)),Local(Aim),Local({1.f,.26f*ShowNumber,0}),
              float(Ease(Lift/.13f)),-.56f+.59f*ShowNumber);
    }
    if (V.Now!=Phase::Talk || !Friend) return;
    if (V.Pick==3)
    {
        const float Word=Window(T,3.62f,4.36f,4.71f,5.29f);
        Reach(Bones,1.f,{.16f,1.224f+.052f*Word,.215f},{-.86f,.42f,.05f},{.11f,.07f,.96f},
              Window(T,1.88f,2.68f,4.79f,5.82f),-.28f);
    }
    else if (V.Pick==2)
        Reach(Bones,1.f,{.188f,1.19f,.175f},{-.86f,.39f,.18f},{-.25f,-.95f,0.f},
              Window(T,3.92f,4.78f,5.04f,5.94f),-.33f);
}
inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0;
    const float Clock=float(std::fmod(V.Clock,1100.)),T=LocalTime(V);
    const auto F=Face(V,Friend);
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    auto& P=Layer.Posture;
    const auto AttentionNow=Look(V,Friend);
    P.Shoulders=(Friend ? -1.f:1.f)*(.21f*AttentionNow.Paper+.37f*AttentionNow.Partner);
    P.Focus=1;P.Pitch=F.Pitch;P.Turn=F.Glance-P.Shoulders;
    P.Lean+=V.Fixing() && Friend ? .097f:.035f*PosadkaFace::Beat(T,.05f,.35f,.87f,1.57f);
    Layer.ShotEyes(F.Glance,F.Pitch);
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    PosadkaFirst::Bow(Bones,.03f-.15f*F.Pitch);
    using namespace PosadkaReunion::Gesture;
    const bool Work=Friend && V.Fixing() && V.Hit;
    if (V.Now==Phase::Talk || V.Now==Phase::Key)
        Conversation(V,Friend,Bones);
    else if (Work || (V.Now!=Phase::Leave && V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev)))
    {
        const auto Chest=Get(Bones,2);
        const auto Ax=Axes::Read(Chest);
        const auto Local=[&](Vec Q)->Vec{return {Q.Dot(Ax.X),Q.Dot(Ax.Y),Q.Dot(Ax.Z)};};
        const bool Lift=Work && V.Now==Phase::Lift;
        const float Side=Friend && !Lift ? 1.f:-1.f;
        const auto Rest=Get(Bones,Side>0 ? 7:11).Point({Side*.1803f,.838f,-.005f});
        const float W=Work ? PosadkaFace::Beat(float(V.T-V.Pressed),0.f,.225f,.48f,.74f):
            PosadkaFace::Beat(T,.13f,.45f,.91f,1.49f);
        const float Up=float(Ease(W/.49f)),U=float(Ease((W-.49f)/.51f));
        const Vec Via{Side*.21f,1.275f,.11f};
        const Vec Wrist=!Work ? Vec{Side*.195f,1.31f,Friend ? .123f:.183f}:Lift ?
            Vec{-.096f,1.012f+float(Height(V))*.01f,.160f}:
            Vec{.236f,1.275f-float(Drive(V))*.058f,.175f};
        const auto Q=Rest*(1.f-Up)+Via*(Up-U)+Wrist*U;
        Reach(Bones,Side,Local(Q+Chest.Point({})*(-1)),Local({0,-1.f+.85f*Up,Up}),Local({1,0,0}),
            float(Ease(W/.13f)),-.56f+.74f*U);
    }
    Layer.Gaze(Rig,Bones,2.f);
    Fixation(V,Friend,Rig,Bones);
    return Layer.Closed;
}
}
