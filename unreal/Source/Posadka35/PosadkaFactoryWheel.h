// Общие имена для запекания и подбора колёс. В исходном парке две
// конструкции (штамповка и литьё), левые и правые экземпляры зеркальны.
#pragma once
#include <string>
namespace PosadkaFactory
{
inline std::string Part(bool Steel,int Corner,int Size=-1)
{
    std::string Prefix=Steel ? "stock_steel_" : "stock_alloy_";
    return Prefix+(Size<0 ? "tyre" : "rim"+std::to_string(Size))+(Corner%2 ? "_r" : "_l");
}
// Противоположные стороны M150 делят шину между осями. В центре
// штамповки открыты крепления, отдельный колпак не устанавливается.
inline std::string Compact(int Corner,int Size=-1)
{
    return std::string("stock_m150_")+(Size<0 ? "tyre" : "rim"+std::to_string(Size))+(Corner%2 ? "_r" : "_l");
}
inline std::string Brake(std::string Model,int Corner)
{
    return Model+"_brake_"+std::to_string(Corner);
}
inline constexpr int Diameter(bool Steel) { return Steel ? 2 : 0; }
}
