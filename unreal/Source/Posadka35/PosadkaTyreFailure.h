// Повреждение корда одного колеса. СИ, кроме угла в локальных осях меша.
// Параметры легковой шины оценочные. Это модель энергии удара и усталости,
// без расчёта отдельных нитей каркаса и без каталожных индексов нагрузки.
#pragma once
#include "PosadkaCordImpact.h"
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

    // Общая усталость от качения и трения о смятую арку растёт по старой
    // модели. Удар дополнительно ослабляет только затронутый участок.
    double Common=0.;
    CordImpact Impacts{};

    static double Opening(double Severity) { return std::clamp(.60+.30*(Severity-1.),.60,1.); }

    bool Rupture(Failure Why,double Severity,double LocalAngle)
    {
        if (Tear>0. || Why==Failure::None || !std::isfinite(LocalAngle) || !(Severity>=1.)) return false;
        Fatigue=1.;
        Tear=Opening(Severity);
        Angle=std::remainder(LocalAngle,2.*std::numbers::pi);
        Cause=Why;
        return true;
    }
    static double RadialStiffness(double Pressure) { return 205000.*(.32+.68*Pressure); }

    // Работа, поглощаемая боковиной до зажатия между кромкой и ободом.
    // 205 кН/м в радиальном направлении. У боковины меньше рабочий ход.
    bool Strike(Failure Why,double NormalSpeed,double SupportedMass,double Section,double Pressure,
                double LocalAngle)
    {
        if (Tear>=1. || Why==Failure::None || !std::isfinite(LocalAngle) || !(NormalSpeed>0. && SupportedMass>0. && Section>0.)) return false;
        const bool Lateral=Why==Failure::Sidewall;
        const double Stroke=std::max(.022,Section*(Lateral ? .59 : .88)-.010);
        const double K=RadialStiffness(Pressure)*(Lateral ? .72 : 1.);
        const double WheelMass=std::clamp(.115*SupportedMass,22.,54.);
        const double Energy=.5*WheelMass*NormalSpeed*NormalSpeed;
        const double Capacity=(.5*K*Stroke*Stroke+(Lateral ? 230. : 330.))*
            (1.-.52*std::min(1.,Common+Impacts.At(LocalAngle)));
        const double Ratio=Energy/Capacity;
        if (Tear>0.)
        {
            // Повторный удар раскрывает прежнюю прорезь только в том же
            // участке корда. За один шаг карты влияние убывает до нуля.
            // Не переносим разрыв и не повторяем удар при статическом смятии.
            const double Gap=std::abs(std::remainder(LocalAngle-Angle,CordImpact::Turn));
            if (Gap>=CordImpact::Pitch) return false;
            const double U=Gap/CordImpact::Pitch;
            const double Next=Opening(Ratio*(1.-U*U*(3.-2.*U)));
            if (!(Next>Tear)) return false;
            Tear=Next;
            return true;
        }
        if (Ratio>=1.) return Rupture(Why,Ratio,LocalAngle);
        // Не суммируем мелкие касания и нормальную работу подвески.
        if (Ratio<=.45) return false;
        Impacts.Add(LocalAngle,.28*std::pow((Ratio-.45)/.55,2.));
        Fatigue=std::min(1.,Common+Impacts.Peak);
        return Common+Impacts.At(LocalAngle)>=1. && Rupture(Why,1.,LocalAngle);
    }
    // Чем ниже давление, тем сильнее гнётся боковина за оборот.
    // Работа трения о смятую арку независима от числа оборотов под нагрузкой.
    bool Work(double Turns,double LoadRatio,double Pressure,double AbrasionJ,
              double FloorAngle,double Sweep,double PinchOffset)
    {
        if (Tear>0.) return false;
        // При предельной усталости даже остаток от деления номинальной
        // нагрузки мог включить поиск разрыва на следующем обороте.
        const double Ratio=LoadRatio/(.43+.57*Pressure);
        const double Excess=Ratio>1.+1.e-12 ? Ratio-1. : 0.;
        const double Flex=std::max(0.,Turns)*Excess*Excess*Excess/450.;
        const double Rub=std::max(0.,AbrasionJ)/36000.;
        const double Cost=Flex+Rub;
        if (!(Cost>0.) || !std::isfinite(Cost) || !std::isfinite(FloorAngle) ||
            !std::isfinite(Sweep) || !std::isfinite(PinchOffset)) return false;
        const double Before=Common;
        Common+=Cost;
        Fatigue=std::min(1.,Common+Impacts.Peak);
        if (Fatigue<1.) return false;
        // Повреждённый участок должен пройти под нагрузкой. При одновременном
        // трении и качении учитываем оба места контакта и выбираем первое.
        const double Ground=Flex>0. ? Impacts.Crossing(FloorAngle,Sweep,Before,Cost) : 2.;
        const double Arch=Rub>0. ? Impacts.Crossing(FloorAngle+PinchOffset,Sweep,Before,Cost) : 2.;
        const bool Pinched=Arch<Ground || (Arch==Ground && Rub>Flex);
        const double Fraction=std::min(Arch,Ground);
        if (Fraction>1.) return false;
        const double Site=FloorAngle+(Pinched ? PinchOffset : 0.)+Sweep*Fraction;
        return Rupture(Pinched ? Failure::Pinch : Failure::Overload,
                       1.+std::max(0.,Common+Impacts.At(Site)-1.),Site);
    }
};
}
