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
    return {At,Side*(Torp ? 82.16:Shape.Parked.Y),Torp ? 79.5:1.5*Shape.Parked.Z,
            std::abs(Y)>Shape.Parked.Y && std::abs(X-At)<35.,Torp && X< -43.25};
}

enum class Phase { Idle, Braking, Approach, Outside };
struct Action
{
    Phase Now=Phase::Idle;
    double Time=0.;
    static constexpr double Patience=.65, Reach=.60, Release=.50;
    bool Waiting() const {return Now==Phase::Braking || Now==Phase::Approach;}
    bool Acting() const {return Now==Phase::Approach || Now==Phase::Outside;}
    float Progress() const
    {
        if (Now==Phase::Outside) return float(1.-Time/Release);
        return Now==Phase::Approach ? float(Time/Reach):0.f;
    }
    void Leave() {Now=Phase::Outside; Time=0.;}

    bool Step(double Dt,bool Press,bool Interrupted,bool Clear,bool Stopped)
    {
        if (!std::isfinite(Dt) || Dt<0 || Dt>.25 || Interrupted || (Press && Waiting()))
        {
            *this={};
            return false;
        }
        if (Now==Phase::Outside && !Press)
        {
            Time+=Dt;
            if (Time+1.e-7>=Release) *this={};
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
            Time=(Stopped && Now==Phase::Outside) ? Reach*Progress():0.;
            Now=Stopped ? Phase::Approach:Phase::Braking;
            return false;
        }
        if (Now==Phase::Braking)
        {
            Time+=Dt;
            if (Time>Patience+1.e-7) *this={};
            else if (Stopped) {Time=0.; Now=Phase::Approach;}
        }
        else if (Now==Phase::Approach)
        {
            Time+=Dt;
            if (Time+1.e-7>=Reach) {*this={}; return true;}
        }
        return false;
    }
};

inline bool MayLeave(bool Grounded,bool Overturned,double SpeedKmh,double Spin)
{
    return Grounded && !Overturned && std::abs(SpeedKmh)<1. && std::abs(Spin)<.15;
}
}
