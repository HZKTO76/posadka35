// №82. На улице слышно, как в закрытом кафе дважды упал один и тот же ключ.
#pragma once
#include "PosadkaGiftProps.h"
#include "PosadkaGiftPose.h"

namespace PosadkaGift
{
using PosadkaFirst::Shot;
using PosadkaFirst::Point;

inline Point Place(const Take& V,int I)
{
    if (I==Phone) return PhonePlace(V);
    if (I==Shadow)
    {
        const float Move=V.Now==Phase::Entry ? PosadkaFace::Beat(float(V.T),4.7f,6.1f,8.63f,11.56f):
            V.Now==Phase::After ? PosadkaFace::Beat(float(V.T),4.82f,6.15f,8.58f,11.7f):0.f;
        return {0.,-6.*Move+std::sin(V.Clock*.75),0.};
    }
    return {};
}
inline double Turn(const Take&,int){return 0.;}
inline double Pitch(const Take& V,int I){return I==Phone ? PhonePitch(V):0.;}
inline bool Visible(const Take& V,int I){return I==Phone ? PhoneVisible(V):I>=0 && I<Total;}
template<class Lamp> inline constexpr auto Lights()
{
    return std::array<Lamp,8>{{
        {{79.,-3.,207.},1.f,.59f,.28f,375.f,345.f,false},
        {{-77.,-171.,243.},.41f,.65f,1.f,1080.f,415.f,false},
        {{96.,180.,219.},1.f,.51f,.2f,506.f,343.f,false},
        {{57.,-103.,147.},1.f,.72f,.41f,23.f,180.f,false},
        {{-126.,126.,129.},.35f,.61f,1.f,645.f,323.f,false},
        {{32.,-57.,139.},.31f,.67f,1.f,9.f,96.f,false},
        {{73.,-206.,273.},.43f,.68f,.92f,520.f,333.f,false},
        {{-197.,-291.,205.},1.f,.42f,.22f,658.f,474.f,false}
    }};
}
inline float Dimmer(const Take& V,int I)
{
    if (I==5) return V.Pick==2 || V.Ready() ? .02f:
        .72f+.27f*Movement::Raise(V)+.35f*Movement::Click(V);
    if (I==4 && V.Now==Phase::Entry)
        return .74f+.82f*PosadkaFace::Beat(float(V.T),.13f,.84f,1.24f,2.9f);
    return 1.f;
}
inline Shot Camera(const Take& V)
{
    const double K=PosadkaFace::Ramp(LocalTime(V),0.f,3.f);
    const auto Close=[&](bool Friend,int Cut)
    {
        const auto M=Where(V,Friend);
        const double S=Friend ? 1.:-1.;
        return Shot{{67.-3.*K,M.Y+S*(22.-3.*K),159.+3.*K},{5.,M.Y,161.},71.,Cut};
    };
    const auto Hatch=[&](int Cut)
    {
        return Shot{{-65.+16.*K,7.,161.},{116.,22.,156.},57.,Cut};
    };
    const auto Pair=[&](int Cut)
    {
        return Shot{{61.,-149.+7.*K,163.},{10.,-20.,154.},67.,Cut};
    };
    switch (V.Now)
    {
    case Phase::Entry:
        if (!V.Part()) return {{-328.+49.*K,-114.+18.*K,186.-13.*K},{78.,13.,141.},66.,751};
        if (V.Part()==1) return Close(false,752);
        if (V.Part()==2) return {{30.+9.*K,-17.,151.-6.*K},{84.,-1.,107.},70.,753};
        return Close(true,754);
    case Phase::Choice:return Pair(755);
    case Phase::Source:
        if (!V.Part()) return {{16.-10.*K,-99.,162.},{40.,-54.,131.},45.,756};
        if (V.Part()==1) return V.Pick==2 ? Close(false,757):Close(true,757);
        return Hatch(758);
    case Phase::Listen:
        if (V.T<2.4) return {{47.-8.*K,91.,151.},{117.,185.,103.},43.,759};
        return {{-18.,-112.+4.*K,159.},{49.,-43.,140.},54.,760};
    case Phase::After:
        if (V.Part()==0) return {{-106.,8.,150.},{22.,9.,145.},78.,761};
        if (V.Part()==1) return Close(true,762);
        if (V.Part()==2) return Hatch(763);
        return Close(false,764);
    case Phase::Review:return {{-139.,-21.,174.},{100.,9.,128.},65.,765};
    default:return Pair(755);
    }
}
}
