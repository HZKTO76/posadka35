// UE world centimetres. Six MI57 shrubs at the profiled MI79 panels.
// Map data © OpenStreetMap contributors, ODbL 1.0.
#pragma once
#include "PosadkaTreeMoves.h"

namespace PosadkaShrubFence
{
inline constexpr PosadkaTreePlacement::Change Changes[]={
    {0,-8940.030,-17966.070,383.180,-8935.152,-18106.915,384.120}, // detail_15, 46
    {1,-7483.110,-20710.070,401.350,-7428.274,-20657.448,401.681}, // detail_15, 29
    {0,-157817.720,103180.570,32.720,-157817.720,103281.570,31.843}, // detail_34, 0
    {0,-158677.210,100780.650,39.280,-158980.210,100543.650,37.044}, // detail_34, 2
    {0,-159016.000,102670.020,18.720,-158970.000,102670.020,19.460}, // detail_34, 3
    {1,-159191.710,102127.260,21.290,-159243.710,102343.260,18.518}, // detail_34, 1
};

inline bool Place(int Kind,double& X,double& Y,double& Z)
{
    return PosadkaTreePlacement::Apply(Changes,Kind,X,Y,Z);
}
}
