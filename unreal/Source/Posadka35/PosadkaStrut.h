// Координаты P35M в локальных сантиметрах UE. Схождение в радианах.
#pragma once
#include "PosadkaBodyField.h"
#include "PosadkaLineup.h"

namespace PosadkaDamage
{
struct WheelDamage
{
    Point Shift;
    double Toe;
};

inline WheelDamage FromStrut(int Corner,Point D)
{
    return {{std::clamp(.77*D.X,-24.,24.),std::clamp(.67*D.Y,-11.,11.),std::clamp(.14*D.Z,-1.,3.)},
            std::clamp(.009*D.X*(Corner%2 ? 1. : -1.),-.24,.24)};
}

inline WheelDamage AtStrut(const Field& Grid,int Corner,Point Strut)
{
    return FromStrut(Corner,Grid.At(Strut));
}

inline Point StrutSite(int Corner,Point Hub)
{
    return Hub+Point{Corner<2 ? 12. : -12.,0.,15.};
}

// Как в APosadkaMode::Mount. Для исходных колёс координаты в см из
// runtime/world.json, vehicles[Source].wheels. Слева Y отрицателен.
inline Point StockHub(int Id,int Corner)
{
    if (PosadkaLineup::CustomHubs(Id))
    {
        const auto P=PosadkaLineup::Hub(Corner,Id);
        return {P.X,P.Y,P.Z};
    }
    const auto Axle=[&](double X,double Y,double Z){ return Point{X,Corner%2 ? Y : -Y,Z}; };
    const bool Rear=Corner>=2;
    switch (PosadkaLineup::Cars[Id].Source)
    {
    case 0: return Axle(Rear ? -115.5 : 127.5,Rear ? 70.0193203737 : 69.8976197865,28.0800012953);
    case 1: return Axle(Rear ? -115. : 127.,Rear ? 69.2722920081 : 69.1510737103,28.0800007617);
    case 2: return Axle(Rear ? -117. : 129.,Rear ? 70.4660989656 : 70.1519764852,28.0800007617);
    case 6: return Axle(Rear ? -118.5 : 130.5,Rear ? 73.0361555290 : 72.7769192706,28.0800007617);
    default: return {};
    }
}
}
