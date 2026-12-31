// №70. На столе два телефона. Утюг принимает заявки, Царёв может
// записать голосовое на свой аппарат вместо включения микрофона.
#pragma once
#include "PosadkaMidnightRun.h"
#include "PosadkaFirstCamera.h"
#include "PosadkaExpression.h"

namespace PosadkaMidnight
{
using Site=PosadkaFirst::Point;
enum Prop {Garage,Bench,Mike,Console,Requests,Recorder,Ledger,Button,Lamp,RecordLamp,Cursor,Total};
inline float LocalTime(const Take& V){return float(std::clamp(V.T-Seconds*V.Part(),0.,Seconds));}
inline bool Open(const Take& V){return V.Now==Phase::Broadcast && V.T+.000001>=.35;}
inline bool LampOn(const Take& V){return (Open(V) && V.Sent!=3) || V.Window();}
inline float Press(const Take& V)
{
    return V.Now==Phase::Broadcast && V.Sent!=3 ?
        PosadkaFace::Beat(float(V.T),.24f,.35f,.57f,.83f):0.f;
}
inline double Swipe(const Take& V)
{
    return V.Now==Phase::Inspect && V.Item==1 ? PosadkaFace::Ramp(float(V.T),.80f,1.40f):0.;
}
inline double Slide(const Take& V)
{
    if (V.Seen&2) return 1.;
    return V.Now==Phase::Inspect && V.Item==2 ? PosadkaFace::Ramp(float(V.T),.87f,1.60f):0.;
}
inline Site Place(const Take& V,int I)
{
    switch (I)
    {
    case Recorder:return {0.,0.,3.};
    case Mike:return {0.,0.,-8.};
    case Ledger:return {61.,11.-4.*Slide(V),92.02};
    case Lamp:case Button:return {49.,-34.,97.32-.64*Press(V)};
    case RecordLamp:return {49.,-9.,97.01};
    case Cursor:return {50.6+3.75*Swipe(V),32.,94.03};
    default:return {};
    }
}
inline bool Visible(const Take& V,int I)
{
    if (I==Lamp) return LampOn(V);
    if (I==RecordLamp) return Open(V) && V.Sent==3;
    if (I==Cursor) return V.Now==Phase::Inspect && V.Item==1;
    return I>=0 && I<Total;
}
inline float Dimmer(const Take& V,int I)
{
    if (I==5)
    {
        if (LampOn(V)) return 1.f;
        if (V.Now==Phase::Count) return .05f+.45f*PosadkaFace::Beat(float(V.T),.40f,.5f,.56f,.72f)
            +.6f*PosadkaFace::Beat(float(V.T),.90f,1.f,1.06f,1.22f);
        return .025f;
    }
    if (I==6) return V.Now==Phase::Entry || (V.Now==Phase::Inspect && V.Item==1) ? .90f:.14f;
    if (I==7) return Visible(V,RecordLamp) ? 1.f:.07f;
    return 1.f;
}
}
