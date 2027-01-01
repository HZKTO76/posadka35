// №76. Сохраняем ось Царёв — Утюг на встречных планах.
// В паузах герой задерживает взгляд на собеседнике или уходит к пульту.
#pragma once
#include "PosadkaSilenceProps.h"
#include "PosadkaBenchHand.h"

namespace PosadkaSilence
{
using PosadkaFirst::Mark;
using PosadkaFirst::Shot;
inline Mark Where(const Take&,bool Friend)
{
    return Friend ? Mark{132.f,0.f,0.f,180.f}:Mark{11.f,0.f,0.f,0.f};
}
inline bool Speaking(const Take& V,bool Friend)
{
    return V.Audible() && V.Say().Actor==(Friend ? Voice::Utug:Voice::Tsarev);
}
inline Shot Camera(const Take& V)
{
    using PosadkaFace::Ramp;
    const int I=V.Part();
    const double K=Ramp(LocalTime(V),0.f,float(Seconds));
    const auto Portrait=[&](bool Friend,int Cut)
    {
        if (Friend) return Shot{{41.+8.*K,68.-7.*K,158.},{118.,0.,157.},48.,Cut};
        return Shot{{100.-8.*K,66.-7.*K,157.},{26.,0.,157.},48.,Cut};
    };
    const auto Keys=[&](int Cut)
    {
        return Shot{{43.+6.*K,41.,142.-4.*K},{59.,48.,100.7},45.,Cut};
    };
    switch (V.Now)
    {
    case Phase::Entry:
        if (!I) return {{46.+9.*K,102.-12.*K,136.},{116.,0.,145.},55.,662};
        if (I==1)
        {
            if (V.Towed && V.T<Seconds+1.) return {{65.,-102.,112.},{112.,-225.,119.},54.,663};
            return Portrait(false,664);
        }
        return Portrait(true,665);
    case Phase::Listen:return {{36.,0.,173.},{51.,0.,105.},54.,666};
    case Phase::Quiet:
        if (!I) return Keys(667);
        return Portrait(I==2,668+I-1);
    case Phase::Choice:return {{70.,184.,157.},{71.,0.,142.},60.,670};
    case Phase::After:
        if (V.Pick==2 && I==1) return {{117.+7.*K,55.-4.*K,132.},{98.+8.*Withdraw(V),19.+5.*Withdraw(V),112.},48.,671};
        if (V.Pick==3 && V.Family && V.Mechanic && !I && V.T<1.3)
            return {{68.,54.,142.-5.*K},{71.,46.,100.6},42.,672};
        if (V.Pick==3 && !V.Family && I==3) return {{184.+26.*K,-28.,141.},{441.,36.,130.},54.,673};
        return Portrait(Speaking(V,true),674+I);
    default:
    {
        const double Drift=Ramp(float(V.T),0.f,6.f);
        return {{42.-24.*Drift,187.+25.*Drift,157.+11.*Drift},{72.,0.,141.},64.,678};
    }
    }
}

inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    using PosadkaFace::Ramp;
    PosadkaFace::Cue F;
    const float T=float(V.T),A=LocalTime(V),S=Friend ? -1.f:1.f;
    const float Breath=float(std::sin(2.36*V.Clock));
    const float Phrase=Speaking(V,Friend) ? Beat(A,0.f,.3f,2.22f,2.75f):0.f;
    const float Sleeve=Friend && V.Hurt && V.Now==Phase::Entry ? Beat(T,0.f,.38f,1.34f,2.44f):0.f;
    const float Cable=Pulling(V) ? Beat(PullTime(V),-.81f,-.21f,.67f,1.83f):0.f;
    float Down=V.Now==Phase::Listen ? .97f:V.Now==Phase::Quiet ? 1.f-Ramp(T,3.32f,4.46f):
        V.Now==Phase::Choice ? .19f:V.Now==Phase::Review ? Ramp(T,.18f,3.f)*.87f:
        V.Now==Phase::After ? Beat(A,.46f,1.f,1.58f,2.4f)*.23f:
        .8f*Beat(T,4.48f,5.12f,6.64f,8.25f);
    if (V.Pick==3 && V.Now==Phase::After && !V.Part() && V.Mechanic && V.Family)
        Down=std::max(Down,1.f-Ramp(T,1.33f,2.42f));
    Down=std::max({Down,Cable,Sleeve});
    F.Glance=S*(.31f*Down+.18f*Cable+.04f*Breath)-Sleeve*.49f;
    if (V.Now==Phase::Listen) F.Glance=S*(V.Monitor-1)*.38f;
    F.Pitch=-.047f-.76f*Down-.064f*Phrase+.031f*Breath;
    F.Squint=.14f+.21f*Sleeve+.23f*Cable+.05f*Breath;
    F.Tension=.51f+.24f*Phrase+.18f*Sleeve+.15f*Cable;
    F.Brow=-.34f-.24f*Phrase-.20f*Sleeve-.10f*Cable+.06f*Breath;
    if (Speaking(V,Friend))
    {
        PosadkaFace::Say(F,V.Say().Text,A-.05f,2.67f);
        if (Friend) F.Round=std::clamp(.32f*Phrase+.58f*F.Round,0.f,1.f);
    }
    return F;
}

inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    using PosadkaFace::Ramp;
    using PosadkaFace::Beat;
    const auto F=Face(V,Friend);
    const float T=float(V.T),Clock=float(std::fmod(V.Clock,2512.));
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    auto& P=Layer.Posture;
    P.Focus=1.f;P.Turn=.84f*F.Glance;P.Pitch=F.Pitch;P.Shoulders=.08f*F.Glance;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    const float Work=V.Now==Phase::Listen ? 1.f:V.Now==Phase::Entry ? Ramp(T,7.43f,8.4f):
        V.Now==Phase::Quiet ? 1.f-Ramp(T,.44f,1.62f):0.f;
    const float Grab=Pulling(V) ? Ramp(PullTime(V),-.76f,.03f):0.f;
    PosadkaFirst::Bow(Bones,.085f+(Friend ? .17f*Grab:.31f*Work));
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    const auto Touch=[&](bool Left,Site Q,float W)
    {
        const auto Goal=PosadkaFirst::Local(Where(V,Friend),{float(Q.X),float(Q.Y),float(Q.Z)});
        PosadkaBenchHand::Hand(Left,Bones,W,Goal,T,0.f,0.f);
    };
    if (!Friend)
    {
        for (int Channel:{1,2})
        {
            const auto Key=Place(V,KeyOne+Channel-1),Knob=Place(V,Fader);
            const float D=V.Now==Phase::Listen && V.Monitor==Channel ?
                Beat(T,0.f,.075f,.29f,.42f):0.f;
            const float Slide=Channel!=V.Motor ? 0.f:V.Now==Phase::Quiet ? 1.f:
                V.Monitor==Channel ? Ramp(T,.29f,.53f):V.PreviousMonitor==Channel ? 1.f-Ramp(T,0.f,.23f):0.f;
            const float Arc=4.f*Slide*(1.f-Slide);
            Touch(Channel==1,{Key.X+(Knob.X-Key.X)*Slide,Key.Y*(1.-Slide),
                (Key.Z+1.411+5.*(1.-D))*(1.-Slide)+(Knob.Z+2.696)*Slide+3.7*Arc},Work);
        }
    }
    else
    {
        if (V.Hurt) PosadkaReunion::Gesture::Reach(Bones,-1.f,{.09f,1.17f,.20f},
            {.83f,.22f,.34f},{-.28f,.74f,-.16f},1.f,-.59f);
        const float Sleeve=V.Hurt && V.Now==Phase::Entry ? Beat(T,.04f,.69f,1.43f,2.52f):0.f;
        if (Sleeve>0.f) PosadkaReunion::Gesture::Reach(Bones,1.f,{-.18f,1.28f,.16f},
            {-.89f,.31f,.11f},{.22f,.71f,-.2f},Sleeve,-.45f);
        if (Grab>0.f)
        {
            const auto Q=Place(V,Plug);
            Touch(true,{Q.X+5.4,Q.Y,Q.Z+1.61},Grab);
        }
    }
    Layer.Clock=0.f;
    Layer.EyeYaw=.54f*F.Glance;
    Layer.EyePitch=.54f*F.Pitch;
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
