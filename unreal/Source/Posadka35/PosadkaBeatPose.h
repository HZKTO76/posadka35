#pragma once
#include "PosadkaBeatDrive.h"
#include "PosadkaPassenger.h"
#include "PosadkaExpression.h"

namespace PosadkaBeat
{
// На ходу Утюг слушает друга, глазами на секунду проверяет правое сиденье.
// Царёв поднимает взгляд от телефона. Контакт кистей и корпуса телефона общий.
inline float Look(const Drive& V)
{
    return V.Playing() ? PosadkaFace::Beat(float(V.T),.26f,.95f,2.08f,3.15f):0.f;
}
inline PosadkaPassenger::Frame Hands(const Drive& V,float Clock)
{
    const float Lift=Look(V);
    auto F=PosadkaPassenger::At(false,0,0,0,Clock,.78f*Lift);
    const float T=float(V.T);
    const float Nod=V.Hit ? PosadkaFace::Beat(T,float(V.At)+.52f,float(V.At)+.61f,float(V.At)+.69f,float(V.At)+.88f):0.f;
    F.HeadPitch-=4.4f+Nod*2.3f;
    F.Z-=11.f+.65f*Nod;
    F.Pitch-=12.f;
    return F;
}
inline PosadkaFace::Cue Expression(const Drive& V,bool Driver,int Mix)
{
    using namespace PosadkaFace;
    Cue C;
    if (!V.Taken) return C;
    const float T=float(V.T);
    const float Strain=Beat(T,1.44f,2.14f,2.7f,3.35f);
    C.Tension=Driver ? .8f+.18f*Strain:.55f+.32f*Strain;
    C.Brow=Driver ? -.68f+.48f*Strain:-.4f-.35f*Strain;
    C.Squint=Driver ? .09f+.07f*Strain:.23f+.29f*Strain;
    if (!V.Playing()) return C;
    if (Driver)
    {
        C.Glance=.076f*Beat(T,1.9f,2.13f,2.29f,2.51f);
        if (V.Hit) Say(C,V.Answer(Mix),T-float(V.At),std::min(2.05f,5.18f-float(V.At)));
        else Say(C,V.Silence(),T-4.2f,.97f);
    }
    else
    {
        C.Glance=-.06f*Beat(T,.12f,.33f,.57f,1.04f);
        C.Pitch=.038f*Look(V);
        Say(C,V.LeadIn(),T-.08f,2.16f);
        if (V.Hit)
        {
            const float Relief=Beat(T,float(V.At)+.12f,float(V.At)+.43f,4.79f,5.18f);
            C.Tension-=.18f*Relief;
            C.Squint-=.08f*Relief;
            C.Brow+=.26f*Relief;
        }
    }
    return C;
}
}
