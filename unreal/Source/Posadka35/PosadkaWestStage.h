// №22. Общая постановка для сцены, игрового рига и контрольного экспорта.
// Локальные координаты фургона в см, X вперёд, Y вправо.
#pragma once
#include "PosadkaWest.h"
#include "PosadkaWardPose.h"

namespace PosadkaWest
{
struct Mark {double X,Y,Z;};
struct Cut {Mark Eye,Look; double Fov;};
inline Mark Cot(const Escape& V){return {-425.+331.5*V.Slide(),0.,62.*V.Hoist()};}
inline Mark Case(const Escape& V)
{
    const double T=V.Bag();
    return {-290.+163.5*T,49.45+3.55*Ease((T-.54)/.20),74.-41.06*Ease((T-.78)/.22)};
}
inline double Pack(const Escape& V){return 1.-V.Ramp();}
inline double Lower(const Escape& V){return 62.*V.Hoist()-8.*Ease((V.LoadTime()-3.59)/.31);}
inline double Fold(const Escape& V){return 1.-.87*Pack(V);}
inline double Dock(const Escape& V){return -217.*(1.-Fold(V))+50.*Pack(V);}
inline Cut Shot(const Escape& V)
{
    const double T=V.Time;
    if (V.Now==Stage::Loading)
    {
        if (T<1.14) return {{-983.+55.*T,-530.,235.},{-246.,0.,106.},57.};
        if (T<2.38) return {{-775.,-353.,144.+55.*V.Hoist()},{-390.,0.,81.+55.*V.Hoist()},49.};
        if (T<3.52) return {{-672.+105.*V.Slide(),-81.,185.},{-303.+125.*V.Slide(),0.,144.},42.};
        if (T<4.57) return {{-393.+56.*V.Bag(),5.,164.},{Case(V).X,61.,Case(V).Z+76.},33.};
        if (T<5.5) return {{-664.,246.-77.*(T-4.57),175.},{-189.,0.,129.},39.};
        return {{583.+43.*(T-5.5),-404.,174.},{34.,-4.,114.},54.};
    }
    if (V.Now==Stage::Question) return {{-127.,55.,195.},{-160.,0.,175.},45.+2.*Ease(T/2.4)};
    if (V.Now==Stage::Reply)
    {
        if (T<2.12) return {{176.,6.,181.},{110.,-49.,177.},41.-2.*Ease(T/2.)};
        return {{-106.,-54.,194.},{-158.,0.,175.},44.-5.*Ease((T-2.12)/1.88)};
    }
    if (V.Now==Stage::Finish) return {{666.,-295.,156.},{74.,0.,104.},44.};
    return {{-815.-4.*V.Speed,-17.*V.Turn,389.},{58.,19.*V.Turn,113.},64.+.26*V.Speed};
}
inline float Timecode(const Escape& V)
{
    const double Pause=V.Now==Stage::Question || V.Now==Stage::Reply ? V.Time:0.;
    return float(std::fmod(V.Ride+V.LoadTime()+Pause,2512.));
}
inline float Release(const Escape& V)
{
    if (V.Now==Stage::Reply) return float(Ease((V.Time-.3)/1.25))*(V.Pick==2 ? .12f:.94f);
    return V.Pick && V.Pick!=2 ? .94f:0.f;
}
inline PosadkaFace::Cue Face(const Escape& V,bool Pilot)
{
    const bool Request=V.Now==Stage::Question,Reply=V.Now==Stage::Reply;
    const float T=float(V.Time),Flinch=float(V.Shake);
    const float Relief=Release(V),Ask=Request ? PosadkaFace::Beat(T,0,.3f,1.91f,2.64f):0.f;
    PosadkaFace::Cue C;
    C.Tension=.46f+.33f*Flinch-.26f*Relief;
    C.Brow=-.32f+.18f*Relief-.29f*Flinch;
    C.Squint=.18f+.38f*Flinch-.12f*Relief;
    if (Pilot)
    {
        const float Check=Reply ? PosadkaFace::Beat(T,.02f,.26f,1.54f,1.94f):0.f;
        C.Glance=.225f*Check+.074f*float(V.Turn);
        C.Pitch=.102f*Check;
        C.Brow+=(V.Pick==2 ? -.34f:.22f)*Check;
        if (Reply) PosadkaFace::Say(C,Line(V.Pick,false),T,1.95f);
    }
    else
    {
        C.Squint+=.15f-.18f*Ask;
        C.Glance=.076f+.12f*Ask;
        C.Pitch=-.084f+.084f*Relief;
        C.Brow+=.34f*Ask;
        if (Request) PosadkaFace::Say(C,Line(0,false),T,2.4f);
        if (Reply) PosadkaFace::Say(C,Line(V.Pick,true),T-2.12f,1.88f);
    }
    return C;
}
inline float Patient(const Escape& V,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Avatar,
                     float* Bones,const PosadkaFace::Cue& Cue)
{
    return PosadkaWard::Pose(7.f,!V.Hurt,Gait,Avatar,Bones,&Cue,Timecode(V),Release(V));
}
}
