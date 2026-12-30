// №29. Одна ось от дверей номера до диктофона на перилах. См UE.
#pragma once
#include "PosadkaSteps.h"
#include "PosadkaStepsPose.h"
#include "PosadkaFirstCamera.h"
namespace PosadkaSteps
{
inline PosadkaFirst::Mark Where(const Take& V,bool Partner)
{
    return {-106.f+32.f*float(V.Progress()),Partner ? 26.f:-26.f,0.f,0.f};
}

inline PosadkaFirst::Shot Camera(const Take& V)
{
    const double X=Where(V,false).X,T=V.T,R=Take::Ease(V.Fraction());
    switch (V.Now)
    {
    case Phase::Start:
        return {{34.-16.*R,5.,140.},{X+9.,0.,146.},58.,33};
    case Phase::Rise:
        return {{X+106.,-76.,120.+24.*R},{X+23.-9.*R,-18.,143.+13.*R},54.,34};
    case Phase::Wait:case Phase::Stride:
        if (V.Done==1 || V.Done==4)
            return {{X+65.,-67.,21.},{X+13.,-7.,15.},78.,35};
        if (V.Done==3)
            return {{X-80.,-106.,144.},{X,1.,145.},70.,36};
        return {{X+166.,-67.,147.},{X+5.,0.,109.},87.,37};
    case Phase::Slip:case Phase::Support:
        return {{X+127.,7.,155.},{X+16.,0.,152.-7.*V.Sway()},76.,38};
    case Phase::Rail:return {{X+128.,-20.,165.},{X+25.,-7.,153.-3.*R},64.,39};
    case Phase::Listen:return {{X+101.,51.,161.},{X+17.,13.,152.},56.,40};
    case Phase::Ready:return {{151.,-12.,135.},{132.,0.,105.},35.,41};
    case Phase::Verse:
        if (T<.60) return {{149.,-13.,127.},{132.,0.,105.},31.,42};
        return {{X+94.-8.*R,-32.,142.},{X+29.,-30.,152.},57.,43};
    case Phase::Play:
        if (T<1.) return {{147.,14.,127.},{132.,0.,105.},35.,44};
        if (T<3.95) return {{X+108.,14.,145.},{X+21.,8.,152.},67.,45};
        return {{X+83.,-35.,154.},{X+27.,-26.,149.},58.,46};
    default:return {{X+179.,21.,158.},{X+24.,0.,132.},66.,47};
    }
}

inline PosadkaFace::Cue Face(const Take& V,bool Partner)
{
    using PosadkaFace::Beat;
    const float T=float(std::min(14.,V.T));
    const float Slip=float(V.Sway()),Lean=float(V.Lean());
    const float Lift=1.f-float(V.Rising());
    const float Effort=V.Now==Phase::Stride ? Beat(float(V.Fraction()),.0f,.25f,.4f,1.f):0.f;
    const bool Look=V.Now==Phase::Start || V.Now==Phase::Rise ||
        V.Now==Phase::Rail || V.Now==Phase::Listen || V.Now==Phase::Support;
    const float Turn=Look ? Beat(T,.07f,.46f,1.34f,float(V.Duration())):0.f;
    const bool Playing=V.Now==Phase::Play;
    const float Listen=Playing ? Beat(T,.55f,1.14f,3.7f,5.6f):0.f;
    // Четыре кивка в общем плане. Две последние доли Царёв слушает замерев.
    float Nod=0;
    if (Playing && V.Mix!=2)
        for (int I=0;I<4;++I)
        {
            const float At=.001f*FootMs(I,V.Late);
            Nod+=Beat(T,At-.02f,At+.10f,At+.17f,At+.44f);
        }
    PosadkaFace::Cue C;
    C.Pitch=-.11f-.12f*Lift-.105f*Effort-.055f*Lean+.16f*Turn-.13f*Nod;
    C.Glance=(Partner ? -1.f:1.f)*(.065f+.34f*Turn+.25f*Slip+.11f*Lean+.20f*Listen);
    C.Brow=-.19f-.27f*Effort-.42f*Slip+.16f*Turn+.21f*Listen;
    C.Squint=.045f+(Partner ? .14f:.24f)*Slip+.10f*Effort+.087f*Lift;
    C.Tension=.21f+(Partner ? .23f:.46f)*(Slip+.4f*Lift)+.20f*Effort+.084f*Turn-.09f*Listen;
    if (Partner==PartnerLine(V) && *Line(V))
    {
        const bool Verse=V.Now==Phase::Verse;
        const float At=Verse && T>=2.f ? T-2.f:T;
        PosadkaFace::Say(C,Line(V),At-.075f,Verse ? 1.84f:float(V.Duration())-.18f);
    }
    return C;
}

inline float Perform(const Take& V,bool Partner,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,float* Bones)
{
    return Pose(Partner,Gait,Rig,Bones,Face(V,Partner),float(std::fmod(V.Clock,2512.)),
        float(V.Progress()),float(V.Rising()),float(V.Sway()),float(V.Lean()));
}
}
