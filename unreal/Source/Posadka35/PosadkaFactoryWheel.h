// Общие имена для запекания и подбора колёс. В исходном парке две
// конструкции (штамповка и литьё), левые и правые экземпляры зеркальны.
#pragma once
#include <string>
#include "PosadkaLineup.h"
namespace PosadkaFactory
{
inline std::string Part(bool Steel,int Corner,int Size=-1)
{
    std::string Prefix=Steel ? "stock_steel_" : "stock_alloy_";
    return Prefix+(Size<0 ? "tyre" : "rim"+std::to_string(Size))+(Corner%2 ? "_r" : "_l");
}
// На штатном R13 колпак входит в сетку диска. Шины обеих осей общие для каждого борта.
inline std::string Compact(int Corner,int Size=-1)
{
    return std::string("stock_m150_")+(Size<0 ? "tyre" : "rim"+std::to_string(Size))+(Corner%2 ? "_r" : "_l");
}
inline std::string Daewoo(bool Tico,int Corner,int Size)
{
    return std::string(Tico ? "stock_tico_rim" : "stock_lanos_rim")+std::to_string(Size)+(Corner%2 ? "_r" : "_l");
}
inline std::string Samara(int Corner,int Size)
{
    return "stock_samara_rim"+std::to_string(Size)+(Corner%2 ? "_r" : "_l");
}
inline std::string TwelveRim(int Corner)
{
    return Corner%2 ? "stock_vaz2112_rim2_r" : "stock_vaz2112_rim2_l";
}
inline std::string PressedTyre(int Id,int Corner)
{
    // 1118, 2110, 2111 и Lanos используют одну покрышку 175/70 R13 с разными дисками.
    const std::string Prefix=Id==PosadkaLineup::Twelve ? "stock_vaz2112" :
        (PosadkaLineup::TenFamily(Id) || Id==PosadkaLineup::Kalina || Id==PosadkaLineup::Lanos) ? "stock_lanos" :
        PosadkaLineup::SamaraRim(Id) ? "stock_samara" : Id==PosadkaLineup::Tico ? "stock_tico" : "stock_m150";
    return Prefix+(Corner%2 ? "_tyre_r" : "_tyre_l");
}
inline std::string Brake(std::string Model,int Corner)
{
    return Model+"_brake_"+std::to_string(Corner);
}
inline constexpr int Diameter(bool Steel) { return Steel ? 2 : 0; }
}
