// №82. Площадка задаётся в сантиметрах UE. У телефона один и тот же
// центр для реквизита и пальцев, включая дыхание и короткий кивок на E.
#pragma once
#include "PosadkaGiftRun.h"
#include "PosadkaFirstCamera.h"
#include "PosadkaKeyPose.h"
#include "PosadkaExpression.h"

namespace PosadkaGift
{
namespace Movement
{
inline float Door(const Take& V)
{
    return V.Now==Phase::After ? PosadkaFace::Beat(float(V.T),.52f,1.28f,2.14f,3.32f):0.f;
}
inline float Raise(const Take& V)
{
    if (V.Now==Phase::Entry) return PosadkaFace::Ramp(float(V.T),.14f,1.78f);
    if (V.Now==Phase::After) return 1.f-PosadkaFace::Ramp(float(V.T),6.94f,9.58f);
    return V.Now==Phase::Idle || V.Now==Phase::Review ? 0.f:1.f;
}
inline float WindowMic(const Take& V)
{
    if (V.Now==Phase::Source) return PosadkaFace::Ramp(float(V.T),6.34f,8.83f);
    if (V.Now==Phase::After) return 1.f-PosadkaFace::Ramp(float(V.T),.23f,1.94f);
    return V.Now==Phase::Listen ? 1.f:0.f;
}
inline float Click(const Take& V)
{
    return V.Now==Phase::Listen && V.Hit>=0. ?
        PosadkaFace::Beat(float(V.T-V.Hit),0.f,.12f,.18f,.41f):0.f;
}
}
inline PosadkaFirst::Mark Where(const Take& V,bool Friend)
{
    if (Friend) return {0.f,-52.f,0.f,7.f};
    return {0.f,52.f+13.f*Movement::Door(V),0.f,-9.f};
}
inline PosadkaFirst::Point PhonePlace(const Take& V)
{
    const double A=Movement::Raise(V),W=Movement::WindowMic(V),K=Movement::Click(V);
    const double Breath=std::sin(V.Clock*1.64);
    return {35.+5.*A+12.*W+6.*A*(1.-A)-.37*K+.19*Breath,
            -60.+4.*A+2.*W+.24*std::sin(V.Clock*1.18),
            111.+20.*A+14.*W-.64*K+.32*Breath};
}
inline double PhonePitch(const Take& V)
{
    return -22.+15.*Movement::Raise(V)+14.*Movement::WindowMic(V)-3.6*Movement::Click(V)
           +.57*std::sin(1.71*V.Clock);
}
inline bool PhoneVisible(const Take& V){return V.Now!=Phase::Idle;}
}
