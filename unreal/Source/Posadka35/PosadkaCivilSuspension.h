// Геометрия четырёх опор машины потока. Все длины в сантиметрах UE.
#pragma once
#include <algorithm>

namespace PosadkaCivil
{
struct WheelProbe
{
    double RoadZ;       // Высота дороги в мире.
    double OffsetZ;     // Вертикальная проекция смещённых X/Y ступицы.
    double MountZ;      // Повреждение стойки в локальных осях.
    bool Hit;
};

struct Suspension
{
    double Lift=0.;     // Общий подъём в локальных осях.
    double Travel[4]{};
    bool Contact[4]{};
};

inline Suspension FitSuspension(const WheelProbe (&Probe)[4],double BaseZ,double Vertical)
{
    constexpr double Bump=4.,Rebound=8.;
    Suspension Result;
    for (int I=0;I<4;++I)
    {
        const auto& P=Probe[I];
        if (!P.Hit) continue;
        Result.Travel[I]=(P.RoadZ-(BaseZ+P.OffsetZ))/Vertical-P.MountZ;
        Result.Lift=std::max(Result.Lift,Result.Travel[I]-Bump);
    }
    for (int I=0;I<4;++I)
    {
        const double Required=Result.Travel[I]-Result.Lift;
        Result.Contact[I]=Probe[I].Hit && Required>=-Rebound;
        Result.Travel[I]=std::clamp(Required,-Rebound,Bump);
    }
    return Result;
}
}
