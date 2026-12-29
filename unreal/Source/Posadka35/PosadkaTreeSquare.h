// Ten existing trees at Oktyabrskaya Square, city_15. UE world centimetres.
// Reconstructed planting positions from project geometry, not surveyed trees.
// Map data © OpenStreetMap contributors, ODbL 1.0.
#pragma once
#include "PosadkaTreeMoves.h"

namespace PosadkaTreeSquare
{
inline constexpr PosadkaTreePlacement::Change Changes[]={
    {8,-21938.210,-7009.190,-35.790,-21128.210,-6049.190,-17.960}, // detail_15, 4
    {10,-16905.280,-13735.470,195.010,-16535.280,-13665.470,201.704}, // detail_15, 4
    {5,-20450.000,-7300.000,8.470,-20970.000,-6650.000,-12.275}, // detail_15, 6
    {5,-20450.000,-11100.000,60.770,-21040.000,-9950.000,6.987}, // detail_15, 10
    {5,-20450.000,-13000.000,103.340,-21080.000,-13680.000,100.033}, // detail_15, 12
    {5,-22005.920,-7953.710,-37.480,-21035.920,-8683.710,-0.756}, // detail_15, 43
    {5,-21942.780,-8997.350,-35.330,-21292.780,-9267.350,-8.351}, // detail_15, 44
    {6,-20450.000,-12050.000,87.030,-21540.000,-12120.000,40.886}, // detail_15, 15
    {6,-21342.840,-14820.010,112.200,-21582.840,-14160.010,95.938}, // detail_15, 34
    {9,-17383.020,-7753.970,79.150,-17563.020,-9333.970,103.155}, // detail_15, 3
};

inline bool Place(int Kind,double& X,double& Y,double& Z)
{
    return PosadkaTreePlacement::Apply(Changes,Kind,X,Y,Z);
}
}
