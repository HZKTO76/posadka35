// Six retained trees at the MI70 path of city_4. UE world centimetres.
// Map data © OpenStreetMap contributors, ODbL 1.0.
#pragma once
#include "PosadkaTreeMoves.h"

namespace PosadkaTreeWalk
{
inline constexpr PosadkaTreePlacement::Change Changes[]={
    {10,-5245.600,-68019.760,-43.570,-5615.600,-68569.760,-55.396},  // detail_4, 0
    {8,-12022.680,-68468.720,-93.220,-11982.680,-68068.720,-94.748}, // detail_4, 54
    {6,-3581.630,-68098.720,-14.610,-3151.630,-68428.720,-11.473},    // detail_4, 2
    {6,-10337.450,-68454.870,-84.240,-10517.450,-68914.870,-83.653}, // detail_4, 14
    {9,-3733.690,-67816.240,-11.380,-3733.690,-67496.240,-7.197},    // detail_4, 50
    {10,-9716.750,-68207.860,-81.440,-9746.750,-67867.860,-82.646}, // detail_4, 54
};

inline bool Place(int Kind,double& X,double& Y,double& Z)
{
    return PosadkaTreePlacement::Apply(Changes,Kind,X,Y,Z);
}
}
