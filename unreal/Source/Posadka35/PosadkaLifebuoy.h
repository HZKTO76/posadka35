// №75. Царёв бросает спасательный круг с причала. Расстояния в метрах,
// время в секундах. Один и тот же расчёт задаёт метку и точку приводнения.
#pragma once
#include <algorithm>
#include <cmath>

namespace PosadkaLifebuoy
{
enum class Phase { Aim, Air, Haul, Held };
struct Cast
{
    static constexpr double Height=1.2, Gravity=9.81, Up=2.6;
    static constexpr double Period=6., Reach=.82, Pull=.86;
    static constexpr double NearM=2., FarM=9.;
    Phase Now=Phase::Aim;
    double Elapsed=0.,RangeM=0.;
    static double Flight(){return (Up+std::sqrt(Up*Up+2.*Gravity*Height))/Gravity;}
    // Механик держит лодку у конца настила, Царёв может шагнуть ближе.
    static double Target(bool Help){return Help ? 5.4:6.4;}
    static bool Touch(double At,bool Help){return std::abs(At-Target(Help))<=Reach;}
    static double Aim(double Time)
    {
        return NearM+(FarM-NearM)*.5*(1.-std::cos(6.283185307179586*Time/Period));
    }
    bool Caught() const {return Now==Phase::Held;}
    bool InReach(bool Help) const {return Now==Phase::Aim && Touch(Aim(Elapsed),Help);}
    double Distance() const
    {
        switch (Now)
        {
        case Phase::Aim:return Aim(Elapsed);
        case Phase::Air:return RangeM*Elapsed/Flight();
        case Phase::Haul:return RangeM*(1.-Elapsed/Pull);
        case Phase::Held:return RangeM;
        }
        return 0.;
    }
    double Elevation() const
    {
        if (Now==Phase::Aim) return Height;
        return Now==Phase::Air ? std::max(0.,Height+Up*Elapsed-.5*Gravity*Elapsed*Elapsed):0.;
    }
    void Advance(double Dt,bool Throw,bool Help)
    {
        if (Caught() || !std::isfinite(Dt) || Dt<=0.) return;
        const double Step=std::min(.1,Dt);
        if (Now==Phase::Aim)
        {
            // Бросок по показанной игроку метке, даже на краю полосы.
            const double Mark=Aim(Elapsed);
            if (Throw)
            {
                RangeM=Mark;
                Now=Phase::Air;
                Elapsed=Step;
            }
            else Elapsed=std::fmod(Elapsed+Step,Period);
            return;
        }
        Elapsed+=Step;
        if (Now==Phase::Air && Elapsed>=Flight())
        {
            Elapsed-=Flight();
            Now=Touch(RangeM,Help) ? Phase::Held:Phase::Haul;
        }
        if (Now==Phase::Haul && Elapsed>=Pull)
        {
            Elapsed-=Pull;
            Now=Phase::Aim;
            RangeM=0.;
        }
    }
};
}
