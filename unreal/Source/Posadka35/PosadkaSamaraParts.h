// Номера совпадают с креплениями кузова. Стиль 0 всегда использует
// штатную деталь, номера 1 и 2 запекаются отдельно для каждого кузова.
#pragma once
#include "PosadkaLineup.h"
#include <array>
#include <string>

namespace PosadkaSamara
{
// У 2111 и 2112 свои файлы. До перехода на базу partner диски и эмаль
// в каждом из них сохранялись в строке torp. Тормоза используют новую базу.
inline constexpr int ProfileSlot(int Id,int Base)
{
    return Id==PosadkaLineup::Eleven || Id==PosadkaLineup::Twelve ? PosadkaLineup::Torp : Base;
}
inline constexpr bool Paired(int Id)
{
    return PosadkaLineup::TenFamily(Id) || Id==PosadkaLineup::Kalina || PosadkaLineup::ClassicSedan(Id);
}
// Правая ПТФ в сантиметрах UE, источник непосредственно перед выпуклым стеклом.
inline constexpr PosadkaFleet::Point FogCenter{204.6,56.31,34.85};
inline constexpr bool HasFog(int Id,int Style)
{
    return PosadkaLineup::SamaraKit(Id) && !PosadkaLineup::ClassicSedan(Id) && Style>=0 && Style<3 &&
        (Paired(Id) || Style==1);
}
inline constexpr PosadkaFleet::Point FogPosition(int Id,int Style=1)
{
    if (Id==PosadkaLineup::Priora) return {207.,42.4,29.45};
    if (Id==PosadkaLineup::Kalina) return {190.,64.,33.};
    if (PosadkaLineup::TenFamily(Id))
    {
        constexpr PosadkaFleet::Point Lamp[]={{206.33,39.8,28.61},{207.64,39.8,27.78},{208.43,44.,26.79}};
        return Lamp[HasFog(Id,Style) ? Style : 0];
    }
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
// Меняются парой. В кузовном комплекте по-прежнему только бамперы и решётка.
inline constexpr Part Headlamps[]={{"headlights",5,3},{"headlights",6,3}};
// Штатная крышка или крышка со спойлером. Смена комплекта её не затрагивает.
inline constexpr Part RearWing{"spoiler",14,3};
inline constexpr bool HasSpoiler(int Id)
{
    return PosadkaLineup::ClassicSedan(Id) || Id==PosadkaLineup::Priora || Id==PosadkaLineup::Kalina ||
        Id==13 || Id==PosadkaLineup::Ten;
}
inline constexpr const Part* ForPanel(int Panel)
{
    for (const auto& P:Parts) if (P.Panel==Panel) return &P;
    return nullptr;
}
inline constexpr const Part* ForPanel(int Id,int Panel)
{
    if (HasSpoiler(Id) && Panel==RearWing.Panel) return &RearWing;
    if (Paired(Id))
        for (const auto& P:Headlamps) if (P.Panel==Panel) return &P;
    return ForPanel(Panel);
}
inline constexpr bool Valid(const Setup& Trim)
{
    for (std::size_t I=0;I<Parts.size();++I)
        if (Trim[I]<0 || Trim[I]>=Parts[I].Count) return false;
    return true;
}
inline std::string Asset(int Id,int Panel,int Style)
{
    const auto* P=ForPanel(Id,Panel);
    if (!PosadkaLineup::SamaraKit(Id) || !P || Style<0 || Style>=P->Count) return {};
    const std::string Name=std::string("panel_")+PosadkaLineup::Cars[Id].Spec.Type+"_"+std::to_string(Panel);
    return Style ? Name+"_style"+std::to_string(Style) : Name;
}
}
