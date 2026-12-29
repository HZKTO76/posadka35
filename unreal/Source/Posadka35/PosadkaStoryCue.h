#pragma once
#include <algorithm>
#include <cmath>

namespace PosadkaStory
{
enum class Outcome { Waiting,Success,Miss };

struct Cue
{
    double Time=0.;
    void Reset() { *this=Cue{}; }
    bool Open() const { return Result==Outcome::Waiting && Time+Epsilon>=Signal && Time<Deadline; }
    bool Early() const { return WasDown && PressedAt<0. && Result==Outcome::Waiting; }
    double Progress() const
    {
        if (Result==Outcome::Success) return 1.;
        return PressedAt<0. ? 0. : std::clamp((Time-PressedAt)/Hold,0.,1.);
    }

    // Down действует с начала шага. Нажатие до сигнала не засчитываем,
    // даже если сигнал попал внутрь длинного кадра.
    Outcome Advance(double Dt,bool Down)
    {
        if (Result!=Outcome::Waiting || !std::isfinite(Dt) || Dt<=0.) return Result;
        if (!Down) PressedAt=-1.;
        else if (!WasDown && Open()) PressedAt=Time;
        WasDown=Down;
        Time=std::min(Deadline,Time+Dt);
        // При совпадении с концом окна полное удержание засчитывается.
        if (PressedAt>=0. && Time+Epsilon>=PressedAt+Hold)
        {
            Time=std::min(Deadline,PressedAt+Hold);
            Result=Outcome::Success;
        }
        else if (Time+Epsilon>=Deadline)
        {
            Time=Deadline;
            PressedAt=-1.;
            Result=Outcome::Miss;
        }
        return Result;
    }

private:
    static constexpr double Signal=.6,Deadline=2.6,Hold=.45;
    static constexpr double Epsilon=2.e-7; // накопленная погрешность float DeltaSeconds
    Outcome Result=Outcome::Waiting;
    double PressedAt=-1.;
    bool WasDown=false;
};
}
