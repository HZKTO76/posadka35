// «Дилайтс». Сцена в см UE. Утюг у стойки, за ней эстрада.
#pragma once
#include "PosadkaDelights.h"
#include "PosadkaDelightsPose.h"
#include "PosadkaFirstCamera.h"
#include <numbers>

namespace PosadkaDelights
{
using PosadkaFirst::Shot;
enum Part { Hall, Counter, Envelope, Dress, Left, Right, Total };
inline double Ease(double V)
{
    V=std::clamp(V,0.,1.);
    return V*V*(3.-2.*V);
}
struct Grip {double Touch=0.,X=55.,Y=10.;};
inline Grip Hand(const Take& V)
{
    if (V.Now==Phase::Show && V.Replay && V.T<1.75)
    {
        const double U=Ease(V.T/.83);
        return {1.-Ease((V.T-.83)/.89),44.+11.*U,25.-15.*U};
    }
    if (V.Now<Phase::Slide) return {};
    if (V.Now==Phase::Slide)
    {
        const double U=Ease((V.T-.83)/.67);
        return {Ease(V.T/.83),55.-11.*U,10.+15.*U};
    }
    if (V.Now==Phase::Choose) return {1.,44.,25.};
    const double T=V.Now==Phase::Pay ? V.T:3.;
    const double A=V.Choice==1 ? Ease(T/1.08):0.;
    return {1.-Ease((T-1.14)/.89),44.+10.*A,25.-21.*A};
}
inline double Pulse(const Take& V)
{
    if (V.Now!=Phase::Show) return 0.;
    double P=0.;
    for (int I=0;I<6;++I)
    {
        const auto D=V.T-V.Beat(I);
        P+=Ease((D+.09)/.09)*Ease((.32-D)/.32);
    }
    return P;
}
struct Movement {PosadkaFirst::Point P;double Yaw=0.,Pitch=0.;};
inline Movement Prop(const Take& V,int I)
{
    const auto G=Hand(V);
    if (I==Envelope) return {{G.X,G.Y,104.}};
    if (I==Hall || I==Counter) return {{}};
    const bool Dance=V.Now==Phase::Show;
    const bool Bow=V.Now==Phase::Answer && V.Marked();
    const bool Encore=V.Now==Phase::Pay && V.Choice==3;
    const double Clock=V.Clock;
    const double S=std::sin(Clock*1.39),P=Pulse(V);
    const double Swing=Dance ? Ease(V.T/.48)*Ease((6.-V.T)/.6):0.;
    const double Arc=Encore ? Ease(V.T/2.5):0.;
    const double Yaw=180.+5.*S+Swing*33.*std::sin(V.T*4.)+360.*Arc;
    const double Rad=Yaw*std::numbers::pi/180.;
    const double X=378.,Y=0.;
    if (I==Dress) return {{X,Y,60.},Yaw};
    const double Side=I==Left ? -1.:1.;
    const double Raise=Bow ? std::sin(V.T*std::numbers::pi/2.):0.;
    const double Wave=std::sin(Clock*2.1+Side);
    const double Fan=std::sin(std::numbers::pi*Arc);
    return {{X-16.*Side*std::sin(Rad),Y+16.*Side*std::cos(Rad),201.},
        Yaw+Side*(53.+5.*S+Swing*17.*Wave),-47.+7.*Wave+Swing*(43.+Side*(36.*std::sin(V.T*3.7)+9.*Wave))+19.*P+62.*Fan+39.*Raise};
}
inline Shot Camera(const Take& V)
{
    const double T=V.T;
    switch (V.Now)
    {
    case Phase::Doors:return {{-117.+37.*Ease(T/2.5),-87.,156.},{224.,16.,139.},63.,48};
    case Phase::Friend:return {{114.,-5.,157.},{13.,1.,158.},55.,49};
    case Phase::Case:case Phase::Ready:return {{19.,-39.,150.},{61.,-7.,106.},61.,50};
    case Phase::Show:
        if (T<1.) return {{27.,-42.,149.},{61.,-23.,107.},42.,51};
        if (T<3.1) return {{143.+20.*Ease((T-1.)/2.1),-52.,145.},{378.,0.,151.},95.,52};
        if (T<4.3) return {{104.,43.,148.},{16.,0.,158.},54.,53};
        return {{199.,75.,158.},{378.,0.,178.},88.,54};
    case Phase::Answer:return {{177.,-38.,131.},{378.,0.,159.},103.,55};
    case Phase::Slide:case Phase::Choose:return {{54.,-33.,151.},{50.,15.,105.},57.,56};
    case Phase::Pay:
        if (T<1.43) return {{99.,18.,132.},{47.,17.,106.},59.,57};
        if (V.Choice==3) return {{168.,-25.,124.},{378.,0.,159.},101.,58};
        return {{93.,-45.,152.},{13.,0.,157.},58.,59};
    case Phase::Reply:return {{115.,-64.,159.},{11.,11.,157.},47.,60};
    default:return {{-97.,105.,153.},{128.,-14.,136.},68.,61};
    }
}
inline PosadkaFace::Cue Face(const Take& V)
{
    using PosadkaFace::Beat;
    const float T=float(std::min(16.,V.T)),P=float(Pulse(V));
    const bool Playback=V.Now==Phase::Show;
    const bool Payment=V.Now==Phase::Pay;
    const float LookDown=float(Hand(V).Touch);
    const float Turn=V.Now==Phase::Friend || V.Now==Phase::Doors || Payment ? Beat(T,.1f,.48f,1.8f,2.46f):0.f;
    const float Breath=V.Now==Phase::Reply ? Beat(T,.18f,.62f,1.6f,2.95f):0.f;
    PosadkaFace::Cue C;
    C.Glance=-.07f-.37f*Turn+.25f*LookDown+(Playback ? .084f*std::sin(T*3.):0.f);
    C.Pitch=-.06f-.23f*LookDown-.094f*P-.16f*Breath;
    C.Tension=.18f+.085f*P+.20f*LookDown+(V.Fight ? .11f:0.f);
    C.Brow=-.16f+.25f*Turn-.14f*LookDown-.18f*Breath;
    C.Squint=.08f+.11f*P+.12f*Breath;
    if (V.Now==Phase::Friend || V.Now==Phase::Slide || Payment)
        PosadkaFace::Say(C,Line(V),T-.09f,float(V.Duration())-.19f);
    return C;
}
}
