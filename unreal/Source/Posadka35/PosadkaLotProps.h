// №77. Коридор четвёртого этажа «Севера». +X от дорожки к 405,
// +Y по ряду нечётных номеров. Размеры декораций и свет в см UE.
#pragma once
#include "PosadkaLotRun.h"
#include "PosadkaFirstCamera.h"
#include "PosadkaExpression.h"
#include <array>

namespace PosadkaLot
{
using Site=PosadkaFirst::Point;
enum Prop {Hall,Rooms,Runner,Phone,Buzzing,QuietScreen,Dial,Ended,Recorder,Total};
inline constexpr Site Writer{0.,-57.,0.},Mate{17.,54.,0.};
inline float LocalTime(const Take& V){return float(std::clamp(V.T-Seconds*V.Part(),0.,Seconds));}
inline float CallStart(const Take& V){return V.Pick==1 ? 0.f:float(2.*Seconds);}
inline bool Calling(const Take& V)
{
    return V.Now==Phase::After && V.T>=CallStart(V) && V.Part()<3;
}
inline bool Report(const Take& V)
{
    // Предмет входит в хват вне кадра до перебивки на Утюга (2,8 с)
    // и уходит после склейки на Царёва (5,6 с).
    return V.Now==Phase::After && V.Pick==2 && V.Muted && V.T+1.e-6>=1.7 && V.T+1.e-6<6.7;
}
inline float ShowTape(const Take& V)
{
    return Report(V) ? PosadkaFace::Beat(float(V.T),1.94f,3.21f,5.4f,6.63f):0.f;
}
inline float Lift(const Take& V)
{
    using PosadkaFace::Beat;
    if (V.Now==Phase::Entry) return .58f*PosadkaFace::Ramp(float(V.T),7.72f,8.4f);
    if (V.Now==Phase::Buzz) return .58f+.26f*Beat(float(V.T),.04f,.86f,1.7f,2.8f);
    if (V.Now==Phase::Reveal) return .58f*(1.f-PosadkaFace::Ramp(float(V.T),.04f,1.28f));
    if (V.Now==Phase::After)
        return Beat(float(V.T),CallStart(V),CallStart(V)+.86f,9.93f,13.12f);
    return 0.f;
}
inline float Rattle(const Take& V)
{
    if (!V.Window()) return 0.f;
    const float T=float(V.T-1.);
    return PosadkaFace::Beat(T,0.f,.042f,.654f,.7f)*std::sin(T*73.f);
}
inline float Touch(const Take& V)
{
    if (V.Now==Phase::After)
        return PosadkaFace::Beat(float(V.T)-CallStart(V),0.f,.157f,.249f,.42f);
    return V.Now==Phase::Buzz && V.Muted && V.Hit>=0. ?
        PosadkaFace::Beat(float(V.T-V.Hit),0.f,.067f,.24f,.42f):0.f;
}
inline double Pitch(const Take& V,int I)
{
    if (I==Recorder) return -24.+12.*ShowTape(V);
    return I>=Phone ? -39.+16.*Lift(V):0.;
}
inline double Turn(const Take&,int){return 0.;}
inline Site Place(const Take& V,int I)
{
    if (I<Phone) return {};
    const double K=Lift(V),Wave=std::sin(1.91*V.Clock),Shake=Rattle(V);
    if (I==Recorder)
    {
        const double U=ShowTape(V);
        return {Mate.X+32.+8.*U,Mate.Y-5.-14.*U,112.+19.*U+.27*Wave};
    }
    return {Writer.X+34.+6.*K,Writer.Y+3.2+.13*Shake,113.+22.*K+.28*Wave+.069*Shake};
}
inline bool Visible(const Take& V,int I)
{
    if (I<0 || I>=Total) return false;
    if (I==Recorder) return Report(V);
    if (I==Buzzing) return V.Window();
    if (I==QuietScreen) return V.Now==Phase::Buzz && V.Muted;
    if (I==Dial) return Calling(V);
    if (I==Ended) return V.Now==Phase::After && V.Part()==3;
    return true;
}
template<class Lamp> inline constexpr auto Lights()
{
    return std::array<Lamp,9>{{
        {{79.,-124.,196.},1.f,.59f,.26f,680.f,339.f,false},
        {{38.,149.,217.},.43f,.63f,1.f,1060.f,393.f,false},
        {{-124.,-68.,171.},.26f,.59f,1.f,472.f,278.f,false},
        {{93.,0.,3.},1.f,.45f,.12f,39.f,77.f,false},
        {{95.,-43.,133.},1.f,.62f,.23f,43.f,95.f,false},
        {{-26.,-423.,235.},.32f,.59f,1.f,1660.f,433.f,false},
        {{-26.,402.,235.},1.f,.51f,.16f,1280.f,412.f,false},
        {{-20.,-758.,201.},1.f,.47f,.21f,1157.f,334.f,false},
        {{30.,-54.,137.},.25f,.79f,1.f,4.8f,59.f,false}
    }};
}
inline float Dimmer(const Take& V,int I)
{
    if (I==8) return Visible(V,Buzzing) ? .85f+.15f*Rattle(V):Calling(V) ? .49f:
        Visible(V,QuietScreen) || Visible(V,Ended) ? .14f:0.f;
    if (I!=3 && I!=4) return 1.f;
    // Чья-то тень проходит за дверью, когда там услышали телефон.
    if (V.Muted || V.Now!=Phase::Reveal) return 1.f;
    const float T=float(V.T)-(I==3 ? .12f:0.f);
    return 1.f-.81f*PosadkaFace::Beat(T,.21f,.55f,.83f,1.35f);
}
}
