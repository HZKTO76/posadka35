// Ушибы корда в координатах материала одной шины. Угол совпадает с углом
// разрыва и меняется относительно дороги при вращении колеса.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

namespace PosadkaTyres
{
struct CordImpact
{
    static constexpr int Samples=48;
    static constexpr double Turn=2.*std::numbers::pi,Pitch=Turn/Samples;
    std::array<float,Samples> Bruise{};
    float Peak=0.f;
    // Первый след задаёт начало отсчёта. Общий поворот всех ударов
    // относительно диска не смещает их между узлами карты.
    double Reference=0.;

    double Coordinate(double Angle) const
    {
        return std::remainder(Angle-Reference,Turn)/Pitch+Samples;
    }
    double At(double Angle) const
    {
        if (!Peak) return 0.;
        const double X=Coordinate(Angle);
        const int I=int(X);
        return std::lerp(double(Bruise[I%Samples]),double(Bruise[(I+1)%Samples]),X-I);
    }

    // Полная нагрузка в двух соседних узлах сохраняет отклик при повторном
    // ударе между делениями. На плечах следа спад до нуля за один шаг.
    // Для радиуса 285 мм шаг по дуге составляет около 37 мм.
    void Add(double Angle,double Cost)
    {
        if (!(Cost>0.)) return;
        if (!Peak) Reference=std::remainder(Angle,Turn);
        const double X=Coordinate(Angle);
        const int I=int(X);
        for (int J=I-1;J<=I+2;++J)
        {
            const double T=std::min(1.,2.-std::abs(X-J));
            float& V=Bruise[J%Samples];
            V=float(std::min(1.,V+Cost*T*T*(3.-2.*T)));
            Peak=std::max(Peak,V);
        }
    }

    // Первое исчерпание ресурса на движущемся пятне контакта. Между
    // соседними узлами и нагрузка за шаг, и карта ушибов линейны.
    // 2 означает, что за текущий шаг порог не достигнут.
    double Crossing(double Start,double Sweep,double Common,double Cost) const
    {
        if (!(Cost>0.) || Common+Cost+Peak<1.) return 2.;
        const double Possible=std::clamp((1.-Peak-Common)/Cost,0.,1.);
        if (!Peak) return Possible;
        const double Delta=Sweep/Pitch;
        double From=Possible;
        const double X=Coordinate(Start+Sweep*From);
        const int Sign=Delta<0. ? -1 : 1;
        const int Next=int(Sign>0 ? std::floor(X) : std::ceil(X))+Sign;
        double A=Common+From*Cost+At(Start+Sweep*From);
        if (A>=1.) return From;
        // С момента, когда отказ стал возможен, до самого слабого
        // участка остаётся не более одного оборота в любую сторону.
        for (int K=0;K<=Samples;++K)
        {
            const double To=Delta==0. ? 1. : std::min(1.,Possible+(Next+K*Sign-X)/Delta);
            const double B=Common+To*Cost+At(Start+To*Sweep);
            if (B>=1.) return std::lerp(From,To,(1.-A)/(B-A));
            if (To>=1.) break;
            A=B;
            From=To;
        }
        return 2.;
    }
};
}
