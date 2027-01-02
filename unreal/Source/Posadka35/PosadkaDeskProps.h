// №91. X от Утюга к прокурору. Y через общую стену к Царёву.
// Кисти, печать и бумага следуют за одними и теми же точками в см UE.
#pragma once
#include "PosadkaDeskRun.h"
#include "PosadkaFirstCamera.h"
#include "PosadkaFirstPose.h"
#include "PosadkaExpression.h"
#include <array>
#include <numbers>

namespace PosadkaDesk
{
using PosadkaFirst::Point;
using PosadkaFirst::Mark;
using PosadkaFirst::Shot;
enum Piece
{
    Office,GlassWall,Cell,Heat,Seats,OakDesk,Lantern,Files,Door,
    Document,Record,Phone,Playback,Meter,Suit,Head,Lips,Lids,Arm,Stamp,Total
};
struct Frame
{
    Point P;
    double Yaw=0.,Pitch=0.;
};
inline constexpr double Rad=std::numbers::pi/180.,Level=74.,MarkTime=8.6;
inline constexpr Point Page{52.5,0.,74.01},Mobile{51.,-31.,74.51},Pipe{31.,47.,91.};
inline double Fade(double T,double A,double B)
{
    const double K=std::clamp((T-A)/(B-A),0.,1.);
    return K*K*(3.-2.*K);
}
inline double Peak(double T,double A,double B,double C,double D)
{
    return Fade(T,A,B)*(1.-Fade(T,C,D));
}
inline float Slot(const Take& V){return float(std::clamp(V.T-Seconds*V.Part(),0.,Seconds));}
inline Point Attach(Frame Q,Point P)
{
    const double A=Q.Yaw*Rad,B=Q.Pitch*Rad;
    const double U=std::cos(B)*P.X-std::sin(B)*P.Z;
    return {Q.P.X+U*std::cos(A)-P.Y*std::sin(A),Q.P.Y+U*std::sin(A)+P.Y*std::cos(A),
            Q.P.Z+std::sin(B)*P.X+std::cos(B)*P.Z};
}
inline bool CellView(const Take& V)
{
    switch (V.Now)
    {
    case Phase::Entry:return (V.T>=2.2 && V.T<3.) || V.Part()==4;
    case Phase::Choice:return V.Reply.Now==WallReply::State::Example;
    case Phase::Answer:return V.Pick==1 && V.Part()==2;
    case Phase::Exit:return V.Part()==1;
    default:return false;
    }
}
inline bool ActorVisible(const Take& V,bool Friend){return Friend!=CellView(V);}
inline Mark Where(const Take&,bool Friend)
{
    return Friend ? Mark{}:Mark{11.f,174.f,0.f,-90.f};
}
inline float VoiceStart(const Take& V)
{
    return V.Now==Phase::Answer && V.Pick==1 && !V.Matched && V.Part()==0 ? .7f:0.f;
}
inline float VoiceSpan(const Take& V)
{
    return V.Now==Phase::Entry && V.Part()==0 ? 2.30f:3.f-VoiceStart(V);
}
inline bool Speaking(const Take& V,Voice Person){return V.Talking() && V.Now!=Phase::Copy && V.Say().Actor==Person;}
inline bool Certified(const Take& V)
{
    return V.Pick==3 && (V.Now>Phase::Answer || (V.Now==Phase::Answer && V.T>=MarkTime));
}
inline double PaperAngle(const Take& V)
{
    // Лист и палец садятся на упор вместе, без перелёта в крайних положениях.
    const double Free=Fade(std::min(V.Turn,1.-V.Turn),0.,.30);
    return 180.*Fade(V.Turn+V.SheetOffset*Free,0.,1.);
}
inline Frame SealArm(const Take& V)
{
    const double T=V.Pick==3 && V.Now==Phase::Answer ? V.T:0.;
    const double Reach=Peak(T,7.67,8.37,8.84,9.61);
    const double Lift=Peak(T,7.39,7.82,8.43,MarkTime)+Peak(T,8.69,8.93,9.39,9.83);
    return {{106.,21.4,81.5},156.+43.5*Reach,14.*Lift};
}
inline Frame Portrait(const Take& V)
{
    const bool Talk=Speaking(V,Voice::Prosecutor);
    const double T=Slot(V),C=V.Clock;
    const double Nod=Talk ? Peak(T,.21,.52,.75,1.12)-.7*Peak(T,1.32,1.81,1.95,2.38):0.;
    const double Check=V.Now==Phase::Answer && V.Pick==3 ? Peak(V.T,6.75,7.32,9.04,10.12):
        V.Now==Phase::Paper ? 1.:V.Now==Phase::Copy ? .79:0.;
    return {{116.8-.58*Nod,-.44,111.7+.21*std::sin(1.75*C)},
         180.+3.1*std::sin(.91*C)+9.*Check,-3.3-6.1*Nod-23.*Check+1.4*std::sin(.95*C)};
}
inline bool Visible(const Take& V,int I)
{
    if (I<0 || I>=Total) return false;
    if (I==Heat || I==Seats) return true;
    if (CellView(V)) return I==Cell;
    if (I==Cell) return false;
    if (I==Record) return Certified(V);
    if (I==Playback || I==Meter) return V.Now==Phase::Copy;
    return true;
}
template<class Prop> inline Prop Motion(const Take& V,int I)
{
    switch (I)
    {
    case Document:case Record:return {Page,PaperAngle(V),0.};
    case Phone:return {Mobile,0.,-90.};
    case Playback:return {Mobile,0.,0.};
    case Meter:return {{Mobile.X,Mobile.Y+10.*(std::clamp(V.T/9.,0.,1.)-.5),Mobile.Z},0.,0.};
    case Head:case Lips:case Lids:
    {
        auto H=Portrait(V);
        if (I==Lips)
        {
            PosadkaFace::Cue Q;
            if (Speaking(V,Voice::Prosecutor)) PosadkaFace::Say(Q,V.Say().Text,Slot(V)-VoiceStart(V)-.058f,VoiceSpan(V)-.15f);
            H.Pitch-=Q.Jaw*6.;
        }
        if (I==Lids) H.Pitch-=7.2*Peak(std::fmod(V.Clock+.19,3.61),2.71,2.78,2.81,2.927);
        return {H.P,H.Yaw,H.Pitch};
    }
    case Suit:return {{123.,0.,0.},180.,0.};
    case Stamp:
    {
        const auto A=SealArm(V);
        return {A.P,A.Yaw,A.Pitch};
    }
    case Arm:
    {
        const double Talk=Speaking(V,Voice::Prosecutor) ? Peak(Slot(V),.13,.72,1.53,2.6):0.;
        return {{106.,-21.4,81.5},184.-13.*Talk,1.6+11.5*Talk};
    }
    case Door:
    {
        const double Open=V.Now==Phase::Exit ? Peak(V.T,6.17,6.96,8.09,8.6):0.;
        return {{-149.,-148.,0.},-84.*Open,0.};
    }
    default:return {};
    }
}
}
