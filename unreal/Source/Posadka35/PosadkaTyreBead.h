// Сход одного борта шины за удерживающий выступ обода. СИ и радианы.
// Усилия и жёсткости оценочные, для легковой бескамерной шины.
#pragma once
#include <algorithm>
#include <cmath>
#include <numbers>

namespace PosadkaTyres
{
struct BeadSeat
{
    // Плюс соответствует борту со стороны +Y ступицы. Угол закреплён
    // в материале шины. Arc — полуугол потерявшей опору дуги.
    double Shift=0.,Angle=0.,Arc=0.;
    double FlexJ=0.;  // обратимая работа боковины до перевала через выступ
    static constexpr double Pi=std::numbers::pi;

    double Loss() const
    {
        return std::abs(Shift)*(.38+.62*Arc/Pi);
    }

    // Работа зажатой боковины может сместить борт к ручью диска.
    // До перевала короткие рывки затухают. Два борта не суммируют усилия.
    bool Push(double Side,double Joules,double HoldN,double LocalAngle,double Sweep)
    {
        if (!(Joules>0.) || Side==0. || !std::isfinite(LocalAngle)) return false;
        if (Shift*Side<0.) return false;
        const double Barrier=4.+.012*HoldN;
        if (!Shift)
        {
            if (FlexJ*Side<0.) FlexJ=0.;
            FlexJ+=std::copysign(Joules,Side);
            if (std::abs(FlexJ)<Barrier) return false;
            Joules=std::abs(FlexJ)-Barrier;
            FlexJ=0.;
            Angle=std::remainder(LocalAngle,2.*Pi);
            Arc=.52;
            Shift=std::copysign(.32,Side);
        }
        // Зона контакта может продолжить сход только рядом с уже
        // открытым участком. Обход через ±π не меняет его сторону.
        const double Phase=std::remainder(LocalAngle-Angle,2.*Pi);
        if (std::abs(Phase)>Arc+.56) return false;
        const double Lift=std::min(1.-std::abs(Shift),Joules/(1.6*Barrier));
        Shift+=std::copysign(Lift,Shift);
        Joules=std::max(0.,Joules-Lift*1.6*Barrier);
        const double Extend=std::min({Pi-Arc,.5*std::abs(Sweep),Joules/(5.*Barrier)});
        // При раскатывании вдоль полки тыльная граница не движется.
        if (Extend>0.)
        {
            Angle=std::remainder(Angle+std::copysign(Extend,Sweep),2.*Pi);
            Arc+=Extend;
        }
        return true;
    }

    static double Retention(double Pressure,double LoadN,double WidthM)
    {
        // Усилие притяжения к закраине от воздуха и трение борта.
        const double Size=std::clamp(WidthM/.175,.7,1.4);
        return (155.+6300.*Pressure)*Size+.043*LoadN;
    }

    // Повторный местный удар по уже приспущенной боковине.
    bool Impact(double Side,double Speed,double SupportedKg,double WidthM,double Air,double LocalAngle)
    {
        if (Air>.32 || !(Speed>0.)) return false;
        const double Hold=Retention(Air,0.,WidthM);
        const double Moving=std::clamp(.115*SupportedKg,22.,54.);
        const double Work=.5*Moving*Speed*Speed*.048;
        if (Work<.008*Hold) return false;
        return Push(Side,Work-.008*Hold,Hold,LocalAngle,0.);
    }

    // Опорная реакция ограничена доступной частью круга сцепления.
    // U, V — скорости вдоль и поперёк плоскости колеса с учётом рыскания.
    bool Scrub(double Dt,double U,double V,double LoadN,double CapacityN,double DragN,
               double WidthM,double Air,double LocalAngle,double Sweep)
    {
        if (FlexJ!=0.) FlexJ*=std::exp(-Dt/.045);
        if (Air>.32 || !(LoadN>0. && CapacityN>0. && Dt>0.) || V==0.) return false;
        const double Slip=std::atan2(std::abs(V),std::max(1.5,std::abs(U)));
        const double Lateral=std::sqrt(std::max(0.,CapacityN*CapacityN-DragN*DragN));
        const double Shear=Lateral*std::sin(1.35*std::atan(9.5*Slip))*std::abs(V)/std::hypot(V,.75);
        const double Hold=Retention(Air,LoadN,WidthM);
        // Доля работы увода расходуется на отжим борта. После перевала
        // выступ больше не препятствует распространению уже начатого срыва.
        const double Spare=Shear-Hold*(Shift ? .38 : 1.);
        if (!(Spare>0.)) return false;
        return Push(V,.13*Spare*std::abs(V)*Dt,Hold,LocalAngle,Sweep);
    }
};
}
