// №88. Геометрия постановочного пролёта в системе координат Харовска, метры UE.
// Данные поля © участники OpenStreetMap, ODbL 1.0.
#pragma once
#include "PosadkaPitch.h"
#include <algorithm>

namespace PosadkaRotor
{
// Вымышленная временная площадка. Высота по сетке city_66 после P35Pitch.
inline constexpr double FieldX=PosadkaPitch::X0,FieldY=PosadkaPitch::Y0,FieldZ=-.768;
inline constexpr double RiverX=-1110.,RiverY=-365.,WaterZ=-2.;
inline constexpr double FlightMetres=671.3002308952381;
inline constexpr double FlightYaw=-2.613947113565183; // радианы, +X к +Y
inline constexpr double FlightDX=(RiverX-FieldX)/FlightMetres,FlightDY=(RiverY-FieldY)/FlightMetres;

// Высота нижней кромки полозьев относительно нуля карты. Вначале
// вертикальный отрыв с FieldZ до LiftZ, затем проход над застройкой.
inline constexpr double LiftZ=8.,CruiseZ=36.,HoverZ=12.;
inline constexpr double ClimbMetres=100.,DescentMetres=86.;
inline constexpr double FlightZ(double Metres)
{
    const auto Ease=[](double T){T=std::clamp(T,0.,1.);return T*T*(3.-2.*T);};
    return LiftZ+(CruiseZ-LiftZ)*Ease(Metres/ClimbMetres)
        -(CruiseZ-HoverZ)*Ease((Metres-(FlightMetres-DescentMetres))/DescentMetres);
}
static_assert(FlightZ(0.)==LiftZ && FlightZ(FlightMetres)==HoverZ);
}
