// №82. Взгляд переходит с окна на друга с задержкой после каждого звука.
#pragma once
#include "PosadkaGiftPhone.h"
#include "PosadkaExpression.h"
namespace PosadkaGift
{
inline float LocalTime(const Take& V){return float(std::clamp(V.T-Seconds*V.Part(),0.,Seconds));}
inline bool Speaking(const Take& V,bool Friend)
{
    return V.Audible() && V.Say().Actor==(Friend ? Voice::Utug:Voice::Tsarev);
}
inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    const float T=float(V.T),A=LocalTime(V),S=Friend ? 1.f:-1.f;
    const float L=T-(Friend ? 0.f:.21f);
    const bool Hear=V.Now==Phase::Listen,After=V.Now==Phase::After;
    const float Shock=Hear ? Beat(L,1.43f,1.76f,1.92f,2.74f)+Beat(L,3.84f,4.15f,4.69f,5.18f):
        After ? Beat(L,.07f,.5f,1.14f,2.54f):0.f;
    const float Look=V.Now==Phase::Entry ? Beat(L,.12f,.83f,4.26f,5.98f)+Beat(L,8.93f,9.71f,10.28f,11.7f):
        V.Now==Phase::Source ? Beat(L,1.24f,2.46f,3.61f,5.67f):
        After ? Beat(L,.34f,.93f,2.17f,3.1f)+Beat(L,8.16f,9.14f,10.74f,11.73f):0.f;
    const float Low=V.Now==Phase::Entry ? Beat(L,6.21f,7.46f,8.26f,9.83f):
        V.Now==Phase::Source ? Beat(L,.12f,.47f,1.25f,2.42f):
        Hear ? .64f*Beat(L,.2f,.59f,1.3f,1.92f):
        After ? Beat(L,2.83f,3.26f,4.56f,5.68f):0.f;
    const float Ease=After && V.Matched ? Beat(T,7.2f,8.6f,10.7f,12.f):0.f;
    PosadkaFace::Cue F;
    F.Glance=S*(.07f+.67f*Look)+.034f*std::sin(1.77f*float(V.Clock))-.19f*Shock;
    F.Pitch=.045f-.31f*Low+.066f*Shock;
    F.Tension=.46f+.46f*Shock-.16f*Ease;
    F.Brow=-.23f-.15f*Low+.79f*Shock;
    F.Squint=.11f+.074f*Low+.12f*Shock;
    F.Downturn=(Friend ? .36f:.08f)+.16f*Shock-.045f*Ease;
    if (Speaking(V,Friend))
    {
        PosadkaFace::Say(F,V.Say().Text,A-.06f,2.84f);
        F.Jaw=std::min(F.Jaw,.44f);F.Round*=.49f;
    }
    return F;
}
}
