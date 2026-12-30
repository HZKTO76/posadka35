// Предметная вставка с пультом. Плоскость телевизора задаётся в см UE.
// Ось его нормали совпадает с осью объектива только на кадрах эфира.
#pragma once
#include "PosadkaBulletin.h"
#include "PosadkaFirstCamera.h"
#include "PosadkaFirstPose.h"
#include "PosadkaExpression.h"

namespace PosadkaBulletin
{
using PosadkaFirst::Mark;
using PosadkaFirst::Point;
using PosadkaFirst::Shot;
inline constexpr Mark Partner{-40.f,10.f,0.f,0.f};
inline constexpr Point Pad{12.,-6.,105.05};
inline constexpr Point Screen{170.,0.,174.};
struct Lamp { Point P; float R,G,B,Flux,Range; };
inline constexpr Lamp Lamps[]={
    {{22.,116.,201.},1.f,.61f,.32f,442.f,364.f},
    {{22.,-116.,201.},1.f,.63f,.38f,499.f,323.f},
    {{-85.,195.,169.},.24f,.51f,1.f,390.f,394.f},
    {{147.,0.,174.},.51f,.74f,1.f,447.f,335.f},
    {{-165.,-101.,205.},.88f,.75f,.64f,242.f,290.f}
};
inline float Output(const Take& N,int I)
{
    if (I!=3) return Lamps[I].Flux;
    const float Scale=N.Now==Phase::Faces ? 1.f:N.Now==Phase::Lead ? .84f:.68f;
    return Lamps[I].Flux*(Scale+.034f*float(std::sin(8.*N.Clock)));
}
inline bool OnAir(const Take& N){return N.Now==Phase::Lead || N.Now==Phase::Faces;}
inline double Ease(double V)
{
    V=std::clamp(V,0.,1.);
    return V*V*(3.-2.*V);
}
inline Shot Camera(const Take& N)
{
    switch (N.Now)
    {
    case Phase::Lead:return {{-12.+25.*Ease(N.T/3.),0.,174.},Screen,53.,0};
    case Phase::Faces:return {{21.,0.,174.},Screen,53.,1};
    case Phase::Reaction:return {{58.,-23.+8.*Ease(N.T/2.8),157.},{-36.,9.,157.},34.,2};
    case Phase::Replay:return {{-16.,-44.,143.},{10.,-4.,106.},46.,3};
    case Phase::Desk:return {{-135.,-118.,141.},{-17.,13.,125.},52.,4};
    case Phase::Align:case Phase::Reject:return {{-2.,-65.,138.},{16.,-4.,102.},53.,5};
    case Phase::Proof:return {{57.,-30.,144.},{-30.,9.,151.},42.,6};
    case Phase::Answer:return {{63.,27.-13.*Ease(N.T/3.15),152.},{-28.,7.,151.},42.,7};
    default:return {{-102.,-81.,146.},{-4.,0.,121.},60.,8};
    }
}
inline PosadkaFace::Cue Face(const Take& N)
{
    const float T=float(std::min(10.,N.T));
    const bool Response=N.Now==Phase::Reaction;
    const float Realize=Response ? PosadkaFace::Beat(T,.03f,.22f,1.7f,2.75f):0.f;
    const bool Down=!OnAir(N) && !Response && N.Now!=Phase::Answer;
    PosadkaFace::Cue C;
    C.Tension=.81f+.19f*Realize;
    C.Squint=.16f+.18f*Realize;
    C.Brow=-.51f+.89f*Realize;
    C.Glance=-.08f+.105f*PosadkaFace::Beat(T,.12f,.28f,.89f,1.2f);
    C.Pitch=Down ? -.17f:.04f-.23f*PosadkaFace::Beat(T,1.64f,2.02f,2.46f,2.79f);
    if (*Line(N)) PosadkaFace::Say(C,Line(N),T-.18f,Response ? 2.44f:2.75f);
    return C;
}
inline float Pose(const Take& N,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,float* Bones)
{
    const auto C=Face(N);
    const float T=float(std::min(N.T,8.)),Clock=float(std::fmod(N.Clock,2048.));
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,true,false);
    const bool Press=N.Now==Phase::Replay;
    const float Weight=Press ? PosadkaFace::Beat(T,.52f,.72f,1.22f,1.53f):0.f;
    const bool Watch=OnAir(N) || N.Now==Phase::Reaction;
    auto& P=Layer.Posture;
    P.Focus=1;
    P.Pitch=Watch ? .055f-.12f*PosadkaFace::Beat(T,1.82f,2.08f,2.51f,2.94f):-.23f;
    P.Turn=Watch ? -.047f:-.20f+.08f*Weight;
    P.Shoulders=.028f*Weight;
    Layer.EyePitch=C.Pitch;Layer.EyeYaw=C.Glance;
    Layer.Gaze(Rig,Bones,2.f);
    Gait.Sample(Clock,0,0,0,0,0,2.f,Bones,&P);
    PosadkaFooting::Align(Rig,Bones,0,0,0);
    PosadkaFirst::Bow(Bones,.07f+(Watch ? 0.f:.14f)+Weight*.12f);
    const float Touch=N.Mark && Press ? 1.f:0.f;
    PosadkaFirst::TouchPadIK(Bones,1.f,PosadkaFirst::Local(Partner,
        {float(Pad.X-5.8-3.*(1.-Weight)),float(Pad.Y),float(Pad.Z+2.39+1.8*(1.-Weight)+1.35*(1.-Touch))}));
    return Layer.Closed;
}
}
