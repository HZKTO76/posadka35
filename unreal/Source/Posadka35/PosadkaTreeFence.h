// World centimetres. Clearance to the profiled MI79 in detail_34.
// Map data © OpenStreetMap contributors, ODbL 1.0.
#pragma once
#include "PosadkaTreeMoves.h"

namespace PosadkaTreeFence
{
inline constexpr PosadkaTreePlacement::Change Changes[]={
    {9,-158622.660,100798.670,39.830,-158622.660,100678.670,40.546}, // detail_34, 4
    {8,-157705.220,102912.360,36.840,-157705.220,102774.360,38.003}, // detail_34, 2
    {8,-159211.690,101317.630,28.230,-159409.690,101317.630,25.444}, // detail_34, 6
};

inline bool Place(int Kind,double& X,double& Y,double& Z)
{
    return PosadkaTreePlacement::Apply(Changes,Kind,X,Y,Z);
}
}
