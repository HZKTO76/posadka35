// №92. Режиссура внешнего плана и часов QTE. Никаких решений о Вите.
#pragma once
#include "PosadkaBend.h"
#include "PosadkaChapters.h"

namespace PosadkaClash
{
using PosadkaBend::Phase;
struct Take
{
    PosadkaBend::Run Game;
    double T=0.,Clock=0.;
    double Grip=-1.,Pull=-1.,Jam=-1.;
    bool Live=false;
    bool Active() const {return Live;}
    double ImpactAge() const {return Clock-5.25;}
    double GripAge() const {return Grip<0. ? -1.:Clock-Grip;}
    double PullAge() const {return Pull<0. ? -1.:Clock-Pull;}
    double JamAge() const {return Jam<0. ? -1.:Clock-Jam;}
    bool Transfer() const {return Game.Now==Phase::Pass && T+1.e-6>=2.6;}
    bool WantsFriend() const {return Pull<0. ? Game.FirstUtug:!Game.FirstUtug;}
    double DoorAngle() const
    {
        if (Game.Now==Phase::Door)
        {
            const double U=std::clamp((T-.18)/.68,0.,1.);
            return 98.*U*U*(3.-2.*U);
        }
        return Game.Now==Phase::Corner || Game.Now==Phase::Done ? 98.:0.;
    }
    void Begin(const PosadkaChapters::Reading& B,bool Utug)
    {
        *this={};
        if (B.Page!=92) return;
        Live=true;
        Game.Begin(Utug,B.Extra(86),B.Extra(91),B.Answered,B.Extra(29));
        Game.Now=Phase::Idle;
    }
    void Switch(bool Utug)
    {
        if (!Transfer()) return;
        Game.PassTo(Utug);
        if (Game.Now==Phase::Pull) {Pull=Clock;T=0.;}
    }
    int Advance(double Dt,bool E)
    {
        if (!Live || !(Dt>0.) || !std::isfinite(Dt)) return 0;
        const double Step=std::min(.1,Dt);
        Clock+=Step;T+=Step;
        if (Game.Now==Phase::Idle)
        {
            if (T+1.e-6<4.) return 0;
            T=0.;Game.Cut(Phase::Brace);return 1;
        }
        if (Game.Now==Phase::Pass || Game.Now==Phase::Done) return 0;
        const auto Old=Game.Now;
        const int Cue=Game.Advance(Step,E);
        if (Old==Phase::Brace && Grip<0. && (Game.Tried || Game.T+1.e-6>=Game.End()))
            Grip=Clock;
        if (Old!=Game.Now && Game.Now==Phase::Jam) Jam=Clock;
        T=Game.T;
        return Cue;
    }
};
}
