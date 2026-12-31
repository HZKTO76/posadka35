// №54. Время от команды водителя на закрытие дверей, сантиметры UE.
// Автобус в локальных осях №15. В сцене смотрит вдоль +Y, правый борт к −X.
#pragma once
#include "PosadkaFirstCamera.h"
#include <numbers>

namespace PosadkaBusStop
{
inline constexpr int BusParts=6;
namespace Street
{
enum Part { Pavement,Hull,BackAxle,FrontAxle,BackLeaf,FrontLeaf };
inline constexpr double RoadZ=-13.,Hub=46.,Hinge=41.8;
inline constexpr double MoveAt=1.85,ShutAt=1.42;
}

// Разгон с плавным набором и сбросом ускорения. На восьмой секунде 30 км/ч.
inline double Travel(double Seconds)
{
    constexpr double T=8.-Street::MoveAt,R=.4;
    const double U=std::clamp(Seconds-Street::MoveAt,0.,T);
    const auto Cube=[](double X){return X>0. ? X*X*X:0.;};
    return (30./.036)/(6.*R*(T-R))*(Cube(U)-Cube(U-R)-Cube(U-(T-R))+Cube(U-T));
}

inline PosadkaFirst::Point BusPlace(double Seconds,int Item)
{
    using namespace Street;
    const double Y=-216.+Travel(Seconds);
    switch (Item)
    {
    case Hull:return {400.,Y,RoadZ};
    case BackAxle:case FrontAxle:return {400.,Y+(Item==FrontAxle ? 207.:-207.),RoadZ+Hub};
    case BackLeaf:case FrontLeaf:return {273.3,Y+320.+(Item==FrontLeaf ? Hinge:-Hinge),RoadZ};
    default:return {};
    }
}

// Компоненты XYZ в градусах соответствуют Roll, Pitch, Yaw.
// В UE положительный Pitch поднимает нос. Для качения вперёд нужен обратный знак.
inline PosadkaFirst::Point BusTurn(double Seconds,int Item)
{
    using namespace Street;
    if (Item==Hull) return {0.,0.,90.};
    if (Item==FrontAxle || Item==BackAxle)
        return {0.,-Travel(Seconds)*180./(Hub*std::numbers::pi),90.};
    if (Item==FrontLeaf || Item==BackLeaf)
    {
        const bool Front=Item==FrontLeaf;
        const double U=std::clamp((Seconds-(Front ? .12:.18))/(ShutAt-.18),0.,1.);
        const double Open=(1.-U)*(1.-U)*(1.+2.*U);
        return {0.,0.,90.+(Front ? -84.:84.)*Open};
    }
    return {};
}
}
