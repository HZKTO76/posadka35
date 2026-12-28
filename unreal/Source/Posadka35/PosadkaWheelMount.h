// Сменные диски. Спицы и бочка одни для всего парка, крепление — по ступице.
// Диаметры в мм в мире, без поправки на величину конкретной шины.
#pragma once
#include "PosadkaLineup.h"
#include <array>
#include <string>

namespace PosadkaWheelMount
{
enum class Kind { VAZ, Daewoo, Lanos, Niva };
struct Pattern
{
    const char* Name;
    int Lugs;
    double Pitch,Bore;
};
inline constexpr Pattern Patterns[]={
    {"vaz",4,98.,58.6}, {"daewoo",4,114.3,69.1}, {"lanos",4,100.,56.6}, {"niva",5,139.7,98.}
};
inline constexpr Kind Family(int Vehicle)
{
    if (PosadkaLineup::Offroad(Vehicle)) return Kind::Niva;
    if (Vehicle==PosadkaLineup::Matiz || Vehicle==PosadkaLineup::Tico) return Kind::Daewoo;
    return Vehicle==PosadkaLineup::Lanos ? Kind::Lanos : Kind::VAZ;
}
inline constexpr const Pattern& For(Kind K) { return Patterns[static_cast<int>(K)]; }
inline constexpr std::array<Kind,4> Kinds={Kind::VAZ,Kind::Daewoo,Kind::Lanos,Kind::Niva};
enum class Cover { Steel, Dark, Cast, Sport };
inline constexpr std::array<Cover,4> Covers={Cover::Steel,Cover::Dark,Cover::Cast,Cover::Sport};
inline constexpr Cover Design(int Option)
{
    switch (Option)
    {
        case 0: return Cover::Steel;
        case 1: return Cover::Dark;
        case 3: case 5: case 6: case 9: case 16: case 18: case 20: case 22: return Cover::Sport;
        default: return Cover::Cast;
    }
}
struct Fit
{
    double Radial,Axial;
    int Side;
};
inline constexpr Fit Scale(int Vehicle,int Corner)
{
    return {1./PosadkaLineup::WheelScale(Vehicle),1./PosadkaLineup::WheelWidthScale(Vehicle),Corner%2 ? 1 : -1};
}
inline std::string Asset(Kind K,Cover C)
{
    return std::string("mount_")+For(K).Name+"_"+std::to_string(static_cast<int>(C));
}
}
