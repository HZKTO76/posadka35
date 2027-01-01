// №90. Сантиметры UE, лица обращены к +X. Площадь и пентхаус
// сменяют друг друга целиком, включая действующего героя и источники света.
#pragma once
#include "PosadkaPardonRun.h"
#include "PosadkaFirstCamera.h"
#include "PosadkaFirstPose.h"
#include <array>
#include <numbers>

namespace PosadkaPardon
{
using PosadkaFirst::Point;
using PosadkaFirst::Mark;
using PosadkaFirst::Shot;
enum Piece
{
    Plaza,Block,Foliage,Office,Window,PaneShadow,Phone,Playback,Cursor,Warn,VoiceMail,Lawyer,
    Drive,Watch,Suite,City,Gallery,Table,Lamps,Deck,Supply,Takeup,Keycap,
    Hall,Door,Uniform,Helmet,Glove,LeftThigh,LeftShin,RightThigh,RightShin,Total
};
struct Frame
{
    Point P;
    double Yaw=0.,Pitch=0.;
};
constexpr double Rad=std::numbers::pi/180.,Level=103.;
inline double Blend(double T,double A,double B)
{
    const auto U=std::clamp((T-A)/(B-A),0.,1.);
    return U*U*(3.-2.*U);
}
inline double Beat(double T,double A,double B,double C,double D)
{
    return Blend(T,A,B)*(1.-Blend(T,C,D));
}
inline Point Mix(Point A,Point B,double K)
{
    return {A.X+K*(B.X-A.X),A.Y+K*(B.Y-A.Y),A.Z+K*(B.Z-A.Z)};
}
inline Point Attach(Frame Q,Point P)
{
    const double A=Q.Yaw*Rad,B=Q.Pitch*Rad;
    const double U=std::cos(B)*P.X-std::sin(B)*P.Z;
    return {Q.P.X+U*std::cos(A)-P.Y*std::sin(A),Q.P.Y+U*std::sin(A)+P.Y*std::cos(A),
            Q.P.Z+std::sin(B)*P.X+std::cos(B)*P.Z};
}
inline float Slot(const Take& V){return float(std::clamp(V.T-3.*V.Part(),0.,3.));}
inline bool Inside(const Take& V){return V.Now==Phase::Raid || V.Now==Phase::Review;}
inline bool AtWindow(const Take& V){return V.Now>=Phase::Pass && !Inside(V);}
inline bool ActorVisible(const Take& V,bool Friend){return Friend==Inside(V);}
inline Mark Where(const Take& V,bool Friend)
{
    if (Friend) return {-49.f,76.f,0.f,0.f};
    return AtWindow(V) ? Mark{}:Mark{-228.f,-112.f,0.f,0.f};
}
inline double Arrest(const Take& V)
{
    if (V.Now==Phase::Switch || V.Now==Phase::Review) return 12.;
    return V.Now==Phase::Trap || V.Now==Phase::Raid ? V.T:0.;
}
inline double GiveUp(const Take& V)
{
    return Inside(V) ? Blend(Arrest(V),6.92,8.27):Blend(Arrest(V),6.29,7.64);
}
inline double HidePhone(const Take& V)
{
    return V.Now==Phase::Message ? Blend(V.T,7.93,8.97):0.;
}
inline Frame Handset(const Take& V)
{
    const auto A=Where(V,false);
    const auto K=HidePhone(V);
    const double D=1.-K;
    return {{A.X+43.-20.*K,A.Y-11.-4.*K,A.Z+134.-42.*K+.36*D*std::sin(V.Clock*1.53)},0.,-20.+11.*K};
}
inline double Push(const Take& V){return V.Now==Phase::Pass ? Blend(V.Held,0.,1.):1.;}
inline double TakeAway(const Take& V){return Blend(Arrest(V),.26,1.03);}
inline Point Disk(const Take& V)
{
    return {38.+17.*Push(V)+43.*TakeAway(V),17.,Level+.009};
}
inline Point Finger(const Take& V)
{
    const auto K=Blend(Arrest(V),.17,.91);
    return {38.+17.*Push(V)-5.62-17.*K,17.,Level+.088+7.*std::sin(K*std::numbers::pi)+3.*K};
}
inline Point Snatch(const Take& V)
{
    const double K=Blend(Arrest(V),0.,.27);
    return {Disk(V).X+14.*(1.-K),17.,Level+2.84*(1.-K)};
}

inline Frame Patrol(const Take& V,int I)
{
    const bool Room=Inside(V);
    const auto M=Where(V,Room);
    const double T=Arrest(V);
    const double U=Room ? Blend(T,6.32,10.62):Blend(T,6.11,9.68);
    const double Walk=std::min(1.,U*(1.-U)*11.);
    const double PhaseStep=4.*std::numbers::pi*U;
    const double Z=87.96-.83*Walk*std::cos(2.*PhaseStep);
    const Frame Q{{M.X-61.-238.*(1.-U),M.Y+45.,Z},-5.,0.};
    if (I==Uniform) return Q;
    if (I==Helmet) return {Attach(Q,{1.,0.,63.}),Q.Yaw-18.+3.*std::sin(2.4*V.Clock),-4.+1.8*std::sin(1.42*V.Clock)};
    if (I==Glove)
    {
        const double Reach=Blend(U,.76,.995);
        return {Attach(Q,{.3,-20.,49.}),Q.Yaw,-47.+5.3*Walk*std::sin(PhaseStep)+47.*Reach};
    }
    // Опорная нога остаётся у пола. Вторая в переносе сгибается в колене.
    const double S=(I==LeftThigh || I==LeftShin) ? -1.:1.;
    const double Swing=Walk*std::sin(PhaseStep)*S;
    const double Lift=std::max(0.,S*std::cos(PhaseStep))*Walk;
    const double Hip=21.*Swing+17.*Lift,Knee=21.*Swing-22.*Lift;
    const double Reach=40.*std::cos(Hip*Rad)+48.*std::cos(Knee*Rad)
        -6.18*std::sin(Knee*Rad)+14.55*std::abs(std::sin(Knee*Rad));
    const Frame A{Attach(Q,{0.,S*10.,Reach-Z+8.*Lift}),Q.Yaw,Hip};
    if (I==LeftThigh || I==RightThigh) return A;
    return {Attach(A,{0.,0.,-40.}),A.Yaw,Knee};
}

inline bool Visible(const Take& V,int I)
{
    if (I<0 || I>=Total) return false;
    if (I>=Uniform) return Arrest(V)>=6.;
    if (I>=Suite) return Inside(V);
    if (Inside(V)) return false;
    if (I==Phone) return !AtWindow(V);
    if (I==Playback || I==Cursor) return V.Now==Phase::Scan;
    if (I==Warn) return V.Now==Phase::Choice || (V.Now==Phase::Message && V.Pick==1);
    if (I==VoiceMail) return V.Now==Phase::Message && V.Pick==2;
    if (I==Lawyer) return V.Now==Phase::Call || V.Now==Phase::Clue;
    if (I==Watch) return AtWindow(V) && (Arrest(V)<1.1);
    if (I==Drive) return AtWindow(V);
    return true;
}
template<class Prop> inline Prop Motion(const Take& V,int I)
{
    if (I>=Uniform && I<Total)
    {
        const auto A=Patrol(V,I);
        return {A.P,A.Yaw,A.Pitch};
    }
    if (I>=Phone && I<=Lawyer)
    {
        const auto Q=Handset(V);
        if (I==Cursor)
        {
            const auto S=std::clamp(int(V.Sample),0,2);
            return {Attach(Q,{0.,(S-1)*3.86,0.}),Q.Yaw,Q.Pitch};
        }
        return {Q.P,Q.Yaw,Q.Pitch};
    }
    switch (I)
    {
    case Door:return {{-285.,63.,0.},-106.*Blend(Arrest(V),6.,6.93),0.};
    case Supply:return {{72.,29.,100.},21.,0.};
    case Takeup:return {{72.,61.,100.},-63.,0.};
    case Drive:return {Disk(V),0.,0.};
    case Watch:return {Snatch(V),0.,0.};
    case PaneShadow:return {{0.,4.3*std::sin(.86*V.Clock)+33.*Blend(Arrest(V),2.18,4.3),.33*std::sin(1.4*V.Clock)},0.,0.};
    default:return {};
    }
}
}
