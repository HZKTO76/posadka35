// №80. Координаты в сантиметрах UE. Положения общие для найденных предметов и рук.
#pragma once
#include "PosadkaReelRun.h"
#include "PosadkaFirstCamera.h"
#include "PosadkaExpression.h"

namespace PosadkaReel
{
using Site=PosadkaFirst::Point;
enum Prop {Hall,Chairs,Booth,Title,Wanted,OrderCard,Ticket,StubEnd,Tray,Envelope,Slip,Drive,Phone,Total};
inline bool Upstairs(const Take& V)
{
    return V.Pick==3 && ((V.Now==Phase::Source && V.Part()>=1) || V.Now>=Phase::Flash);
}
inline bool Raised(const Take& V)
{
    return V.Now==Phase::Source && (V.Part()==0 || (V.Part()==1 && V.Pick==1));
}
inline bool Filming(const Take& V)
{
    return (V.Now==Phase::Source && V.Part()==2) || V.Now==Phase::Flash ||
           (V.Now==Phase::After && V.Part()<2);
}
inline float LocalTime(const Take& V){return float(std::clamp(V.T-Seconds*V.Part(),0.,Seconds));}
inline float Drawer(const Take& V)
{
    if (V.Now!=Phase::Search) return V.Now>=Phase::Choice ? 1.f:0.f;
    const float T=float(V.T);
    if (V.Caught) return PosadkaFace::Ramp(T,.42f,1.f);
    return PosadkaFace::Ramp(T,.42f,1.f)-.51f*PosadkaFace::Beat(T,1.8f,2.06f,2.16f,2.85f);
}
inline float RaisePhone(const Take& V)
{
    if (V.Now==Phase::Flash) return 1.f;
    if (V.Now==Phase::Source && V.Part()==2) return PosadkaFace::Ramp(LocalTime(V),0.f,1.64f);
    return V.Now==Phase::After ? 1.f-PosadkaFace::Ramp(float(V.T),.13f,2.f):0.f;
}
inline double Pitch(const Take& V,int I)
{
    if (I==Phone) return -24.+34.*RaisePhone(V);
    if (I==Drive) return Raised(V) ? -31.-6.*std::sin(1.6*V.T):-90.;
    return 0.;
}
inline double Turn(const Take&,int){return 0.;}
inline Site Place(const Take& V,int I)
{
    const double X=13.+22.8*Drawer(V);
    if (I==Tray || I==Envelope || I==Slip) return {X,0.,33.};
    if (I==Drive)
    {
        if (!Raised(V)) return {X,0.,34.12};
        const bool Other=V.Part()==1;
        return {38.+2.*std::sin(V.T),Other ? 51.:13.,87.+2.3*std::sin(2.*V.T)};
    }
    if (I==Phone)
    {
        const double K=RaisePhone(V);
        return {37.+4.*K,4.+.34*std::sin(2.*V.Clock),(Upstairs(V) ? 115.:77.)+29.*K+.29*std::sin(1.4*V.Clock)};
    }
    if (I==Ticket || I==StubEnd) return {20.,-33.,65.1};
    return {};
}
inline bool Visible(const Take& V,int I)
{
    const bool Loft=Upstairs(V);
    const bool News=(V.Now==Phase::Flash && V.T+1.e-6>=.8) || V.Now>=Phase::After;
    switch (I)
    {
    case Booth:return Loft;
    case Title:return !News;
    case Wanted:return News && !V.Showing();
    case OrderCard:return V.Showing();
    case StubEnd:return !Loft && V.Stub;
    case Drive:return V.Now<=Phase::Choice || Raised(V);
    case Phone:return Filming(V);
    case Slip:return !Loft && (V.Now<Phase::Search || V.Caught || (V.Now==Phase::Search && V.T<2.07));
    case Hall:case Chairs:case Ticket:case Tray:case Envelope:return !Loft;
    default:return false;
    }
}
template<class Lamp> inline constexpr auto Lights()
{
    return std::array<Lamp,8>{{
        {{161.,105.,178.},.59f,.75f,1.f,685.f,443.f,false},
        {{-94.,-127.,176.},1.f,.55f,.26f,635.f,370.f,false},
        {{199.,-142.,229.},.87f,.69f,.47f,361.f,452.f,false},
        {{361.,3.,179.},.85f,.93f,1.f,1380.f,491.f,false},
        {{-38.,314.,217.},1.f,.38f,.16f,475.f,347.f,false},
        {{-137.,3.,202.},.38f,.57f,1.f,284.f,359.f,false},
        {{74.,-18.,32.},1.f,.68f,.34f,15.f,104.f,false},
        {{83.,-44.,135.},.92f,.23f,.12f,169.f,244.f,false}
    }};
}
inline float Dimmer(const Take& V,int I)
{
    if (I==3) return V.Showing() ? 1.09f:1.f;
    if (I==6) return V.Now==Phase::Search || V.Now==Phase::Choice ? 1.f:.11f;
    if (I==7) return V.Now==Phase::After ? .8f*PosadkaFace::Beat(float(V.T),6.2f,7.2f,7.68f,9.3f):.04f;
    if (I==0) return .84f+.055f*float(std::sin(V.Clock*18.))+(V.Showing() ? .46f:0.f);
    return 1.f;
}
}
