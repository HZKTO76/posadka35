// Номера совпадают с P35Niva и креплениями мягкого кузова.
#pragma once
#include <string>

namespace PosadkaNiva
{
inline constexpr int Model=17;
inline constexpr char Id[]="expedition";
// Объединённая огибающая багажника и рампы в локальных сантиметрах кузова.
inline constexpr double RackRear=-149., RackFront=34., RackSide=68., RackBottom=160., RackTop=186.6;
inline constexpr bool TrailPanel(int K)
{
    return K==0 || K==2 || K==3 || K==7 || (K>=8 && K<=13);
}
inline constexpr int RimTint(bool Trail) { return Trail ? 0xcc7625 : 0xe2e2d9; }
inline std::string Rim(int Corner,int Size)
{
    return "stock_niva_rim"+std::to_string(Size)+(Corner%2 ? "_r" : "_l");
}
inline std::string Mirror(int Side)
{
    return Side ? "niva_mirror_r" : "niva_mirror_l";
}
inline std::string TrailTyre(int Corner)
{
    return Corner%2 ? "stock_niva_trail_tyre_r" : "stock_niva_trail_tyre_l";
}
inline std::string Asset(int K,bool Trail)
{
    return "panel_niva_"+std::to_string(K)+(Trail && TrailPanel(K) ? "_trail" : "");
}
}
