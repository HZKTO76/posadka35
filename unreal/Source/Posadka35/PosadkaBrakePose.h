// Штатный рычаг ВАЗ-2114. Сантиметры, +X вперёд, +Y вправо, +Z вверх.
// Точка крепления — нижний торец первой трубки в torp_0.
#pragma once
#include "PosadkaLineup.h"
#include "PosadkaRig.h"

namespace PosadkaBrakePose
{
using PosadkaRig::Vec;
inline constexpr Vec Pivot{-20.f,0.f,38.f};
inline constexpr auto Driver=PosadkaLineup::Layout(PosadkaLineup::Torp).Driver;
inline constexpr Vec Local{Pivot.X-float(Driver.X),Pivot.Y-float(Driver.Y),Pivot.Z-float(Driver.Z)};

struct Movement
{
    float Hand,Angle=0.f;
    // В последней части движения пальцы уже замкнуты. Обратный ход
    // сначала опускает рычаг, затем разжимает пальцы. Старый кузов
    // без отдельной детали сохраняет прежнюю длительность жеста.
    explicit Movement(float Weight,bool Mounted):Hand(Weight)
    {
        if (!Mounted || !(Weight>0.f)) return;
        constexpr float Contact=.81f;
        Hand=std::min(1.f,Weight/Contact);
        const float T=std::clamp((Weight-Contact)/(1.f-Contact),0.f,1.f);
        Angle=.165f*T*T*(3.f-2.f*T);
    }
};

struct Rotation
{
    float S,C;
    explicit Rotation(float Angle):S(std::sin(Angle)),C(std::cos(Angle)){}
    Vec Vector(Vec V) const {return {C*V.X+S*V.Z,V.Y,C*V.Z-S*V.X};}
    Vec Point(Vec P) const {return Local+Vector(P+Local*(-1.f));}
};
}
