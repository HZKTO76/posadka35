// №86. Общие координаты C++ для UE и внешней проверки.
#pragma once
#include "PosadkaRoofPose.h"
#include <array>

namespace PosadkaRoof
{
using PosadkaFirst::Shot;
inline double Turn(const Take& V,int I)
{
    if (I==Streamer) return 128.+8.*std::sin(5.*V.Clock);
    if (I!=Host && I!=Lug) return 0.;
    const double T=LocalTime(V);
    const auto WordNow=V.Say();
    const double Accent=WordNow.Actor==(I==Host ? Voice::Gosha:Voice::LugMug) ?
        PosadkaFace::Beat(float(T),.02f,.65f,1.22f,2.85f):0.;
    return (I==Host ? 1.:-1.)*(1.7*std::sin(V.Clock*1.45)+6.*Accent);
}
inline Point Place(const Take& V,int I)
{
    if (I==Lid) return Hinge;
    if (I==Streamer) return Vane;
    if (I==Keycap) return {0.,0.,-.3*KeyTravel(V)};
    if (I==Host || I==Lug)
    {
        const double X=I==Host ? 245.:199.,Y=I==Host ? 130.:27.;
        const double A=Turn(V,I)*.0174532925199433;
        return {X-X*std::cos(A)+Y*std::sin(A),Y-X*std::sin(A)-Y*std::cos(A),.20*std::sin(1.41*V.Clock+I)};
    }
    return {};
}
inline double Pitch(const Take& V,int I)
{
    if (I==Streamer) return V.RibbonAngle();
    if (I!=Lid || V.Now!=Phase::Listen) return 0.;
    const float T=float(V.T);
    const float Shut=V.Matched ? PosadkaFace::Ramp(T,float(V.Hit),float(V.Hit)+.14f):
        PosadkaFace::Ramp(T,4.08f,4.25f);
    const float Bounce=V.Matched ? 0.f:PosadkaFace::Beat(T,4.25f,4.32f,4.34f,4.43f);
    return -24.*PosadkaFace::Ramp(T,.05f,2.7f)*(1.-Shut)-3.*Bounce;
}
inline bool Visible(const Take&,int I){return I>=0 && I<Total;}
template<class Light> inline constexpr auto Lights()
{
    return std::array<Light,8>{{
        {{98.,-98.,252.},.44f,.73f,1.f,1060.f,514.f,false},
        {{-233.,96.,207.},1.f,.57f,.32f,1110.f,431.f,false},
        {{307.,-186.,201.},1.f,.038f,.014f,360.f,225.f,false},
        {{350.,214.,185.},1.f,.066f,.02f,572.f,316.f,false},
        {{194.,-39.,255.},1.f,.65f,.39f,624.f,312.f,false},
        {{556.,0.,198.},.29f,.44f,.85f,4500.f,1500.f,false},
        {{-108.,-99.,211.},.29f,.42f,1.f,386.f,372.f,false},
        {{109.,102.,167.},1.f,.73f,.52f,218.f,261.f,false}
    }};
}
inline float Dimmer(const Take& V,int I)
{
    return I==2 || I==3 ? .64f+.36f*float(.5+.5*std::cos(V.Clock*3.14)):1.f;
}
inline Shot Camera(const Take& V)
{
    const double K=PosadkaFace::Ramp(LocalTime(V),0.f,3.f);
    const auto Portrait=[&](bool Friend,int Cut,double Angle)
    {
        const auto M=Where(V,Friend);
        return Shot{{99.-12.*K,M.Y+Angle,160.+3.*K},{5.,M.Y,160.},61.,Cut};
    };
    const auto Pair=[&](int Cut){return Shot{{105.,-61.+14.*K,154.},{5.,6.,146.},78.,Cut};};
    const auto Threat=[&](int Cut){return Shot{{82.+13.*K,-36.,154.},{217.,78.,155.},57.,Cut};};
    const auto HostView=[&](int Cut){return Shot{{109.+8.*K,54.,155.},{235.,126.,155.},57.,Cut};};
    switch (V.Now)
    {
    case Phase::Entry:
        switch (V.Part())
        {
        case 0:return {{-178.+38.*K,-181.,206.},{124.,15.,138.},79.,831};
        case 1:return HostView(832);
        case 2:return Threat(833);
        case 3:return HostView(834);
        case 4:return Portrait(true,835,25.);
        default:return Portrait(false,836,-28.);
        }
    case Phase::Listen:
        if (V.T<1.95) return Pair(837);
        return {{20.,-43.+4.*K,173.},{54.,47.,114.},66.,838};
    case Phase::After:
        switch (V.Part())
        {
        case 0:return Threat(839);
        case 1:return HostView(840);
        case 2:return V.Matched ? Threat(841):Portrait(false,841,-31.);
        default:return Portrait(true,842,19.);
        }
    case Phase::Choice:return {{128.,-31.,161.},{4.,1.,144.},74.,843};
    case Phase::Source:
        switch (V.Part())
        {
        case 0:return {{23.+7.*K,109.,136.},{51.,109.,96.},52.,844};
        case 1:return Portrait(V.Partner,845,V.Partner ? 34.:-34.);
        case 2:return Portrait(false,846,-22.);
        case 3:return Pair(847);
        default:return Portrait(true,848,19.);
        }
    case Phase::Review:return {{-122.,107.,211.},{166.,34.,134.},82.,849};
    default:return {};
    }
}
}
