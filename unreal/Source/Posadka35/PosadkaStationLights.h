// Семь светильников перрона «Харовская». Перенос строго на величину
// смещения линз в detail_39 относительно исходного world.json, см UE.
#pragma once

#include <cmath>

namespace PosadkaStationLights
{
struct Lamp
{
    double X,Y,Shift;
};

inline constexpr Lamp Row[]={
    {35133.81,32060.34,-53.411560},
    {37109.69,32370.02,-12.879333},
    {39085.57,32679.70, 21.586426},
    {41061.45,32989.37, 50.348022},
    {43037.33,33299.05, 75.186279},
    {45013.21,33608.73,104.939453},
    {46989.09,33918.41,161.623474}
};

inline double Height(double X,double Y,double Z)
{
    if (std::abs(Z-597.)<.01)
        for (const auto& P:Row)
            if (std::abs(X-P.X)<.01 && std::abs(Y-P.Y)<.01) return Z+P.Shift;
    return Z;
}
}
