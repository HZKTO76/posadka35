// Номера совпадают с креплениями кузова. Стиль 0 всегда использует
// штатную деталь, номера 1 и 2 запекаются отдельно для каждого кузова.
#pragma once
#include "PosadkaLineup.h"
#include <array>
#include <string>

namespace PosadkaSamara
{
// Правая ПТФ в сантиметрах UE, источник непосредственно перед выпуклым стеклом.
inline constexpr PosadkaFleet::Point FogCenter{204.6,56.31,34.85};
inline constexpr PosadkaFleet::Point FogPosition(int Id)
{
    return PosadkaLineup::Samara2(Id) ? PosadkaFleet::Point{208.25,53.20,29.85} : FogCenter;
}
inline constexpr bool FogEnabled(bool RoadLights,bool Lens,bool Attached)
{
    return RoadLights && Lens && Attached;
}
struct Part { const char* Id; int Panel,Count; };
inline constexpr std::array<Part,3> Parts{{
    {"fbumper",2,3},{"rbumper",3,3},{"grille",7,3}
}};
using Setup=std::array<int,Parts.size()>;
inline constexpr const Part* ForPanel(int Panel)
{
    for (const auto& P:Parts) if (P.Panel==Panel) return &P;
    return nullptr;
}
inline constexpr bool Valid(const Setup& Trim)
{
    for (std::size_t I=0;I<Parts.size();++I)
        if (Trim[I]<0 || Trim[I]>=Parts[I].Count) return false;
    return true;
}
inline std::string Asset(int Id,int Panel,int Style)
{
    const auto* P=ForPanel(Panel);
    if (!PosadkaLineup::SamaraKit(Id) || !P || Style<0 || Style>=P->Count) return {};
    const std::string Name=std::string("panel_")+PosadkaLineup::Cars[Id].Spec.Type+"_"+std::to_string(Panel);
    return Style ? Name+"_style"+std::to_string(Style) : Name;
}
}
