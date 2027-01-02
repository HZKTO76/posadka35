// Manual F only. Hold a request while the last step decelerates, then
// transfer possession exactly once. Reset/mission returns bypass this clock.
#pragma once
#include <algorithm>
#include <cmath>
#include "PosadkaLineup.h"

namespace PosadkaDoorway
{
struct Mark
{
    double X,Y,Z;
    bool Panel;
    bool Rear;

    // Rack uses X left, UE uses Y right. The latch is bit zero and
    // hinges are bits one and two. Any release invalidates a fixed pull.
    int Leaf() const {return (Rear ? 10:8)+int(Y>0.);}
    template<class Rack> bool Fixed(const Rack& Panels) const
    {
        return Panel && Panels.Broken(Leaf())==0;
    }
};

// Car-local centimetres. Only the Samara 2114 has surveyed pulls here.
// Other bodies use their belt line, with no assumption of a handle socket.
inline Mark Locate(int Model,double X,double Y)
{
    const auto& Shape=PosadkaLineup::Layout(Model);
    const bool Torp=Model==PosadkaLineup::Torp;
    const double Side=Y<0. ? -1.:1.;
    // The two stamping centres in P35TorpBody::Handles. Both sides use
    // the same local X. Keep clear of the outer lip when reaching down.
    const double Pull=X< -43.25 ? -86.2 : -.3;
    const double At=Torp ? Pull:std::clamp(X+10.,Shape.Driver.X-36.,Shape.Driver.X+57.);
    return {At,Side*(Torp ? (X< -43.25 ? 82.41:82.16):Shape.Parked.Y),Torp ? 79.5:1.5*Shape.Parked.Z,
            std::abs(Y)>Shape.Parked.Y && std::abs(X-At)<35.,Torp && X< -43.25};
}

enum class Phase { Idle, Braking, Approach, Outside, Unlatch };
struct Action
{
    Phase Now=Phase::Idle;
    double Time=0.;
    // Bits 0..3 correspond to Rack doors 8..11. Other cars and forced
    // transfers keep their previous timings and do not rotate any panels.
    unsigned Doors=0;
    bool Through=false,Reversing=false;
    // Cut on the second foot entering. The cockpit insert ends on the
    // normal driving pose before the game transfers possession.
    static constexpr double Interior=2.50, Crossing=Interior+1.;
    double Across() const {return Through ? std::clamp(Time-Reach,0.,Crossing):0.;}
    static constexpr double Patience=.65, Reach=.60, Release=.50, Swing=.40;
    double Extra() const {return Through ? Crossing:Doors ? Swing:0.;}
    double Stroke() const
    {
        if (!Doors) return 0.;
        if (Through) return std::min(1.,Across()/1.2);
        const double T=Now==Phase::Approach ? Time-Reach :
                       Now==Phase::Outside ? Swing-Time :
                       Now==Phase::Unlatch ? Time:0.;
        return T<1.e-7 ? 0. : T+1.e-7>=Swing ? 1. : T/Swing;
    }
    static double Ease(double T) {return T*T*(3.-2.*T);}
    bool StartExit(double Dt,bool Press,unsigned Mask)
    {
        if (Now==Phase::Unlatch)
        {
            if (Press || !(Dt>=0. && Dt<=.25)) {*this={};return false;}
            Time+=Dt;
            return Time+1.e-7>=Swing;
        }
        if (!Press) return false;
        *this={};
        if (!Mask) return true;
        Now=Phase::Unlatch;
        Doors=Mask;
        return false;
    }
    bool Waiting() const {return Now==Phase::Braking || Now==Phase::Approach;}
    bool Acting() const {return Now==Phase::Approach || Now==Phase::Outside;}
    float Progress() const
    {
        if (Now==Phase::Outside) return float(std::clamp(1.-(Time-Extra())/Release,0.,1.));
        return Now==Phase::Approach ? float(std::min(1.,Time/Reach)):0.f;
    }
    void Leave(unsigned Mask=0) {Now=Phase::Outside; Time=0.; Doors=Mask;}

    bool Step(double Dt,bool Press,bool Interrupted,bool Clear,bool Stopped,unsigned Mask=0,bool Room=false)
    {
        // A second F retraces the planted steps instead of teleporting
        // a partially seated rig back to the pavement.
        if (Through && Waiting() && !Interrupted && Clear && Stopped && Dt>=0. && Dt<=.25 &&
            (Reversing || Press))
        {
            if (Press) Reversing=!Reversing;
            if (Reversing && (Time-=Dt)<=1.e-7) *this={};
            return false;
        }
        if (!std::isfinite(Dt) || Dt<0 || Dt>.25 || Interrupted || (Press && Waiting()))
        {
            *this={};
            return false;
        }
        if (Now==Phase::Outside && !Press)
        {
            Time+=Dt;
            if (Time+1.e-7>=Release+Extra()) *this={};
            return false;
        }
        if (!Clear || (Now==Phase::Approach && !Stopped))
        {
            *this={};
            return false;
        }
        if (Press)
        {
            // A quick return during the exit animation reverses the existing
            // reach instead of dropping the arm to the idle pose in one frame.
            Time=(Stopped && Now==Phase::Outside) ? Reach*Progress()+Swing*Stroke():0.;
            // Reversing an exit uses the short stroke which is already visible.
            Through=Room && Mask && Stopped && Now!=Phase::Outside;
            Doors=Stopped ? Mask:0;
            Now=Stopped ? Phase::Approach:Phase::Braking;
            return false;
        }
        if (Now==Phase::Braking)
        {
            Time+=Dt;
            if (Time>Patience+1.e-7) *this={};
            else if (Stopped) {Time=0.; Now=Phase::Approach; Doors=Mask; Through=Room && Mask;}
        }
        else if (Now==Phase::Approach)
        {
            Time+=Dt;
            if (Time+1.e-7>=Reach+Extra()) {*this={}; return true;}
        }
        return false;
    }
};

inline bool MayLeave(bool Grounded,bool Overturned,double SpeedKmh,double Spin)
{
    return Grounded && !Overturned && std::abs(SpeedKmh)<1. && std::abs(Spin)<.15;
}
}
