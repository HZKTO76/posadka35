// №83. Синяя Кубена за окном, узкая полоса света на руке в дверях.
#pragma once
#include "PosadkaWharfPose.h"
namespace PosadkaWharf
{
using PosadkaFirst::Shot;
using PosadkaFirst::Point;
inline Point Place(const Take& V,int I)
{
    if (I==Bronze) return {58.,-12.,95.};
    if (I==Drive) return DiskPlace(V);
    return Shift(I,OpenDoor(V),V.Clock);
}
inline double Turn(const Take&,int I){return I==Bronze ? -13.:0.;}
inline double Pitch(const Take&,int){return 0.;}
inline bool Visible(const Take&,int I){return I>=0 && I<Total;}
template<class Light> inline constexpr auto Lights()
{
    return std::array<Light,8>{{
        {{57.,-72.,126.},1.f,.65f,.32f,99.f,255.f,false},
        {{150.,-154.,197.},.39f,.63f,1.f,1835.f,516.f,false},
        {{313.,137.,195.},1.f,.62f,.27f,1026.f,240.f,false},
        {{192.,73.,151.},1.f,.63f,.41f,24.f,146.f,false},
        {{-116.,104.,231.},.41f,.68f,1.f,790.f,437.f,false},
        {{112.,99.,226.},1.f,.68f,.41f,155.f,268.f,false},
        {{161.,-10.,171.},1.f,.57f,.27f,96.f,129.f,false},
        {{-211.,-228.,219.},1.f,.45f,.19f,898.f,472.f,false}
    }};
}
inline float Dimmer(const Take& V,int I)
{
    if (I==3) return .04f+.96f*OpenDoor(V);
    if (I==5) return 1.f-.60f*OpenDoor(V);
    return 1.f;
}
inline Shot Camera(const Take& V)
{
    const double K=PosadkaFace::Ramp(LocalTime(V),0.f,3.f);
    const auto Close=[&](bool Friend,int Cut)
    {
        const auto M=Where(V,Friend);
        const double S=Friend ? 1.:-1.;
        return Shot{{74.-4.*K,M.Y+S*(26.-3.*K),156.+3.*K},{5.,M.Y,160.},66.,Cut};
    };
    const auto Glass=[&](int Cut)
    {
        return Shot{{-79.+21.*K,12.,157.},{198.,-9.,154.},49.,Cut};
    };
    const auto Figure=[&](int Cut)
    {
        return Shot{{21.+5.*K,-26.,119.},{58.,-12.,107.},76.,Cut};
    };
    switch (V.Now)
    {
    case Phase::Entry:
        if (!V.Part()) return {{-312.+62.*K,-125.,189.-12.*K},{78.,-14.,132.},67.,771};
        if (V.Part()==1) return Close(false,772);
        if (V.Part()==2) return Glass(773);
        return {{89.,-2.,152.},{3.,3.,147.},88.,774};
    case Phase::Choice:return {{-94.,-134.,178.},{18.,-6.,143.},68.,775};
    case Phase::Source:
        if (!V.Part()) return V.Pick==2 ? Close(false,776):Figure(776);
        if (V.Part()==1) return V.Pick==3 ? Close(true,777):Glass(777);
        return V.Pick==3 ? Glass(778):Close(true,778);
    case Phase::Listen:
        if (V.T<1.9) return {{-46.,-5.+9.*K,162.},{198.,117.,149.},54.,779};
        return {{17.,7.+5.*K,145.},{42.,31.,98.},58.,780};
    case Phase::After:
        if (V.Part()==0) return V.Passed ? Close(true,781):Close(false,781);
        if (V.Part()==1) return {{89.+12.*K,35.,155.},{239.,132.,150.},55.,782};
        if (V.Part()==2) return {{156.+9.*K,96.,144.},{219.,117.,132.},41.,783};
        if (V.Part()==3) return Figure(784);
        if (V.Part()==4) return Glass(785);
        return Close(false,786);
    case Phase::Review:return {{-197.,-86.,171.},{144.,46.,135.},76.,787};
    default:return {};
    }
}
}
