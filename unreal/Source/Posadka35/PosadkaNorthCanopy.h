// Обочины Молодёжной, D1. Три существующих экземпляра detail_96.
// Исходные корни из world.json. Новые места подобраны по габаритам
// дороги и P35M. Геодезической привязки отдельных деревьев нет.
#pragma once
#include <cmath>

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

// До перехода в координаты плитки, сантиметры. Индексы экземпляров
// непостоянны, поэтому проверяем вид дерева и все три координаты.
// У корня сохраняется заглубление в поверхность MI78.
inline bool PlaceSpruce(int Kind,double& X,double& Y,double& Z)
{
    if(!std::isfinite(X) || !std::isfinite(Y) || !std::isfinite(Z)) return false;
    for(const auto& M:Spruces)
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
}
