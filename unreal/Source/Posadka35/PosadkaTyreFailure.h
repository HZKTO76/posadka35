// Повреждение корда одного колеса. СИ, кроме угла в локальных осях меша.
// Параметры легковой шины оценочные. Это модель энергии удара и усталости,
// без расчёта отдельных нитей каркаса и без каталожных индексов нагрузки.
#pragma once
#include <algorithm>
#include <cmath>
#include <numbers>

namespace PosadkaTyres
{
enum class Failure : unsigned char { None,Sidewall,BottomOut,Pinch,Overload };

struct Casing
{
    double Fatigue=0.;      // расход запаса корда, 0..1
    double Tear=0.;         // размер местного разрыва, 0..1
    double Angle=0.;        // место в материале, вращается вместе с шиной
    Failure Cause=Failure::None;

    bool Rupture(Failure Why,double Severity,double LocalAngle)
    {
        if (Tear>0. || Why==Failure::None || !std::isfinite(LocalAngle) || !(Severity>=1.)) return false;
        Fatigue=1.;
        Tear=std::clamp(.60+.30*(Severity-1.),.60,1.);
        Angle=std::remainder(LocalAngle,2.*std::numbers::pi);
        Cause=Why;
        return true;
    }
    // Работа, поглощаемая боковиной до зажатия между кромкой и ободом.
    // 205 кН/м в радиальном направлении. У боковины меньше рабочий ход.
    bool Strike(Failure Why,double NormalSpeed,double SupportedMass,double Section,double Pressure,
                double LocalAngle)
    {
        if (Tear>0. || !(NormalSpeed>0. && SupportedMass>0. && Section>0.)) return false;
        const bool Lateral=Why==Failure::Sidewall;
        const double Stroke=std::max(.022,Section*(Lateral ? .59 : .88)-.010);
        const double K=205000.*(.32+.68*Pressure)*(Lateral ? .72 : 1.);
        const double WheelMass=std::clamp(.115*SupportedMass,22.,54.);
        const double Energy=.5*WheelMass*NormalSpeed*NormalSpeed;
        const double Capacity=(.5*K*Stroke*Stroke+(Lateral ? 230. : 330.))*(1.-.52*Fatigue);
        const double Ratio=Energy/Capacity;
        if (Ratio>=1.) return Rupture(Why,Ratio,LocalAngle);
        // Не суммируем мелкие касания и нормальную работу подвески.
        Fatigue+=.28*std::pow(std::max(0.,(Ratio-.45)/.55),2.);
        return Fatigue>=1. && Rupture(Why,1.,LocalAngle);
    }
    // Чем ниже давление, тем сильнее гнётся боковина за оборот.
    // Работа трения о смятую арку независима от числа оборотов под нагрузкой.
    bool Work(double Turns,double LoadRatio,double Pressure,double AbrasionJ,
              double FloorAngle,double Sweep,double PinchOffset)
    {
        if (Tear>0.) return false;
        const double Excess=std::max(0.,LoadRatio/(.43+.57*Pressure)-1.);
        const double Flex=std::max(0.,Turns)*Excess*Excess*Excess/450.;
        const double Rub=std::max(0.,AbrasionJ)/36000.;
        const double Remaining=1.-Fatigue;
        const double Cost=Flex+Rub;
        Fatigue+=Cost;
        if (Fatigue<1. || !(Cost>0.)) return false;
        // Порог пройден внутри шага. На скорости даже за 1/120 с
        // материал шины успевает повернуться на десятки градусов.
        const double Fraction=std::clamp(Remaining/Cost,0.,1.);
        const bool Pinched=Rub>Flex;
        const double Site=FloorAngle+(Pinched ? PinchOffset : 0.)+Sweep*Fraction;
        return Rupture(Pinched ? Failure::Pinch : Failure::Overload,
                       1.+std::max(0.,Fatigue-1.),Site);
    }
};
}
