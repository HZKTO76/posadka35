// Door-side anticipation and release. Actor space in metres, P35G axes.
// Only the upper body changes. The locomotion solver owns both feet.
#pragma once
#include "PosadkaReunionPose.h"

namespace PosadkaDoorway
{
struct Pose
{
    using Vec=PosadkaRig::Vec;
    Vec Target{},Inward{};
    float Time=0,Gain=0,Side=0;
    bool AtPanel=false;

    void Track(float T,Vec Point,bool Panel,float Dt,Vec Normal={})
    {
        if (!(T>0) || !Point.Valid(5.f))
        {
            Gain=std::max(0.f,Gain-std::clamp(Dt,0.f,.25f)/.18f);
            if (!Gain) *this={};
            return;
        }
        // Pick the nearer arm once. Looking around must not swap hands.
        if (!Gain) Side=Point.X>0 ? 1.f:-1.f;
        Gain=1.f;
        Target=Point;
        Inward=Normal;
        Time=std::min(T,1.f);
        AtPanel=Panel;
    }
    float Bend() const
    {
        return Gain*PosadkaReunion::Gesture::Ramp((Time-.14f)/.85f);
    }
    void Look(PosadkaDuoPose::Layer& Layer) const
    {
        if (!Gain) return;
        using PosadkaReunion::Gesture::Ramp;
        const float Glance=Gain*Ramp(Time/.36f),Head=Gain*Ramp((Time-.06f)/.62f);
        const float Yaw=std::clamp(std::atan2(-Target.X,std::max(.02f,Target.Z)),-1.25f,1.25f);
        auto& P=Layer.Posture;
        P.Focus+=Head*(1.f-P.Focus);
        P.Turn+=Head*(.42f*Yaw-P.Turn);
        P.Pitch+=Head*(-.26f-P.Pitch);
        P.Shoulders+=Bend()*.23f*Yaw;
        const float Low=AtPanel ? Ramp((1.05f-Target.Y)/.23f)*Ramp((Target.Z+.45f)/.30f):0.f;
        P.Load+=Bend()*.28f*Low*Ramp((Target.Z-.1f)/.4f);
        P.Lean+=Bend()*(.055f+.045f*Low)*Yaw;
        P.Bank+=Bend()*.22f*Low*Yaw;
        Layer.EyeYaw+=Glance*(.155f*Yaw-Layer.EyeYaw);
        Layer.EyePitch+=Glance*(-.14f-Layer.EyePitch);
    }
    void Hand(float* Bones) const
    {
        using namespace PosadkaReunion::Gesture;
        if (!Bones || !Gain || !AtPanel) return;
        const float Lateral=Target.X*Side;
        const float Distance=std::hypot(Target.X,Target.Z);
        // No reaching through the torso or back across a parked car.
        // Straight-on approaches use the same arm even if the target
        // drifts a few centimetres across the centre as the view turns.
        const float Front=Ramp((Target.Z-.12f)/.22f);
        const float W=Gain*Ramp((Time-.19f)/.70f)*Ramp((Lateral+.20f*Front-.10f*(1.f-Front))/.20f)
            *Ramp((Target.Z+.45f)/.30f)*Ramp((.96f-Distance)/.25f);
        if (W<=0.f) return;
        const auto Chest=Get(Bones,2);
        const auto Local=[&](Vec A)
        {
            return Vec{A.Dot(Chest.Rotate({1,0,0})),A.Dot(Chest.Rotate({0,1,0})),A.Dot(Chest.Rotate({0,0,1}))};
        };
        const Vec Shoulder{.1803f*Side,1.383f,-.005f};
        // Keep the palm in the door frame while the leaf swings. The
        // vector to the actor's centre changes with both stance and yaw.
        const auto Radial=Vec{Target.X,0,Target.Z}.Unit();
        const float Orient=Ramp((Inward.Dot(Radial)-.60f)/.20f);
        const auto Towards=(Radial*(1.f-Orient)+Inward*Orient).Unit();
        const Vec Across{-Side*Towards.Z,0,Side*Towards.X};
        const Vec Mark=Target+Towards*(-.112f)+Vec{0,.147f,0}+Across*.019f;
        const Vec Delta=Local(Mark+Chest.Point({})*(-1.f))+Shoulder*(-1.f);
        const float Span=std::sqrt(Delta.Size2());
        if (Span<.09f) return;
        const Vec Wrist=Shoulder+Delta*(.527f/std::max(.527f,Span));
        // Aim() takes the local X axis of the hand. Reflecting the
        // target alone would leave the other palm facing upwards.
        Reach(Bones,Side,Wrist,Local(Towards*.70f+Vec{0,-.74f,0}+Across*.04f),
              Local((Towards*.42f+Vec{0,.76f,0}+Across*.20f)*Side),W,-.62f);
    }
};
}
