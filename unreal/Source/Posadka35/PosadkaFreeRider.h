// Спокойная поездка по городу. Для сцен с телефоном остаются их собственные часы.
#pragma once
#include "PosadkaPassenger.h"

namespace PosadkaPassenger
{
inline Frame Cruise(bool Utug,float Seconds)
{
    // Three different pauses in a glance across the cabin. Start on the
    // boarding key. The eyes find the driver before the head turns.
    const float T=std::fmod(Seconds,48.f)+(Utug ? .38f:0.f);
    const auto EaseAt=[&](float Begin,float End,float Width,float Lead=0.f)
    {
        const float Now=T+Lead;
        return std::clamp(std::min((Now-Begin)/Width,(End-Now)/Width),0.f,1.f);
    };
    const auto Look=[&](float Lead)
    {
        return EaseAt(3.55f,6.35f,.69f,Lead)+.74f*EaseAt(15.2f,16.82f,.62f,Lead)
            +EaseAt(34.36f,36.28f,.57f,Lead);
    };
    const float Turn=Look(0.f);
    auto F=At(Utug,0,0,0,Seconds,Turn);
    F.EyeLead=Look(.16f)-Turn;
    return F;
}
}
