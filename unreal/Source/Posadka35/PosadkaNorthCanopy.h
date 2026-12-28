// Обочины Молодёжной, D1. Существующие экземпляры detail_96.
// Исходные корни из world.json. Новые места подобраны по габаритам
// дороги и P35M. Геодезической привязки отдельных деревьев нет.
#pragma once
#include <cmath>
#include <cstddef>

namespace PosadkaNorthRoad
{
struct SpruceMove
{
    int Species;
    double OldX,OldY,OldZ,NewX,NewY,NewZ;
};
inline constexpr SpruceMove Spruces[]={
    {9,-156561.83,-126439.91,122.03,-156876.963,-126926.830,120.589},
    {10,-157279.31,-118076.98,80.78,-157737.489,-117630.134,74.777},
    {10,-156353.38,-118545.62,88.81,-155426.877,-118555.233,92.218}
};

// Ели за изгибом у ограды и двух домов. Проверены с тремя сетками.
// Исходные деревья группы nature_9 в detail_96, индексы 69, 100 и 104.
inline constexpr SpruceMove EdgeSpruces[]={
    {9,-156103.61,-118943.21,93.14,-156143.610,-120218.210,103.043},
    {9,-157234.02,-127080.28,119.53,-157204.020,-126865.280,119.992},
    {9,-156013.62,-128166.06,118.22,-156593.620,-127196.060,120.607}
};

// До перехода в координаты плитки, сантиметры. Индексы экземпляров
// непостоянны, поэтому проверяем вид дерева и все три координаты.
// У корня сохраняется заглубление в поверхность MI78.
template<std::size_t N>
inline bool AdjustSpruce(const SpruceMove (&Moves)[N],int Kind,double& X,double& Y,double& Z)
{
    if(!std::isfinite(X) || !std::isfinite(Y) || !std::isfinite(Z)) return false;
    for(const auto& M:Moves)
    {
        if(Kind!=M.Species || std::abs(X-M.OldX)>.001 ||
            std::abs(Y-M.OldY)>.001 || std::abs(Z-M.OldZ)>.001) continue;
        X=M.NewX;
        Y=M.NewY;
        Z=M.NewZ;
        return true;
    }
    return false;
}

inline bool PlaceSpruce(int Kind,double& X,double& Y,double& Z)
{
    return AdjustSpruce(Spruces,Kind,X,Y,Z);
}
inline bool PlaceEdgeSpruce(int Kind,double& X,double& Y,double& Z)
{
    return AdjustSpruce(EdgeSpruces,Kind,X,Y,Z);
}
}
