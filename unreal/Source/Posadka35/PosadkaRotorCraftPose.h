// №88. Координаты относительно пола кабины. +X к носу, +Y вправо, Z вверх, см UE.
#pragma once
#include "PosadkaFirstCamera.h"

namespace PosadkaRotor::Craft
{
enum Piece {Hull,Interior,Engine,Main,Tail,Total};
inline constexpr PosadkaFirst::Point Cyclic{33.,9.,78.},Collective{24.,-28.,72.},
    DogSpot{-93.,31.,0.},Mast{-68.,31.,250.},Gearbox{-728.,9.,146.},Nose{162.,31.,49.};
inline constexpr double Ground=-66.,Radius=521.,TailRadius=86.,Ratio=5.4;

template<class Prop> inline Prop Motion(int I,double Rev)
{
    if (I==Main) return {Mast,std::fmod(Rev,1.)*360.,0.};
    if (I==Tail) return {Gearbox,0.,std::fmod(-Rev*Ratio,1.)*360.};
    return {};
}
}
