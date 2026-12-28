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
    return PosadkaLineup::TenFamily(Id) || Id==PosadkaLineup::Kalina || PosadkaLineup::ClassicStyle(Id) ||
        PosadkaLineup::DaewooCover(Id);
}
// Правая ПТФ в сантиметрах UE, источник непосредственно перед выпуклым стеклом.
inline constexpr PosadkaFleet::Point FogCenter{204.6,56.31,34.85};
inline constexpr bool HasFog(int Id,int Style)
{
    if (Id==PosadkaLineup::Troyka) return Style>=0 && Style<3;
    if (PosadkaLineup::DaewooCover(Id)) return Style==1 || Style==2;
    return PosadkaLineup::SamaraKit(Id) && !PosadkaLineup::ClassicStyle(Id) && Style>=0 && Style<3 &&
        (Paired(Id) || Style==1);
}
inline constexpr PosadkaFleet::Point FogPosition(int Id,int Style=1)
{
    if (Id==PosadkaLineup::Troyka)
        return {207.35,25.,Style==2 ? 58.91 : Style==1 ? 56.81 : 57.};
    if (Id==PosadkaLineup::Tico)
        return Style==1 ? PosadkaFleet::Point{164.,47.9,30.2} : Style==2 ?
            PosadkaFleet::Point{163.1,50.8,28.7} : PosadkaFleet::Point{};
    if (Id==PosadkaLineup::Lanos)
        return Style==1 ? PosadkaFleet::Point{193.5,52.8,28.8} : Style==2 ?
            PosadkaFleet::Point{191.7,56.,28.4} : PosadkaFleet::Point{};
    if (Id==PosadkaLineup::Priora) return {207.,42.4,29.45};
    if (Id==PosadkaLineup::Kalina) return {190.,64.,33.};
    if (PosadkaLineup::TenFamily(Id))
    {
        constexpr PosadkaFleet::Point Lamp[]={{206.33,39.8,28.61},{207.64,39.8,27.78},{208.43,44.,26.79}};
        return Lamp[HasFog(Id,Style) ? Style : 0];
    }
    return PosadkaLineup::Samara2(Id) ? PosadkaFleet::Point{208.25,53.20,29.85} : FogCenter;
}
// Линейный цвет пучка после фильтра. У круглых стёкол «Спринта»
// жёлтая тонировка, остальные варианты сохраняют тёплый галоген.
inline constexpr std::array<float,3> FogColor(int Id,int Style)
{
    if (Id==PosadkaLineup::Troyka && Style==2) return {1.f,.57f,.046f};
    return {1.f,.84f,.61f};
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
    return PosadkaLineup::ClassicStyle(Id) || Id==PosadkaLineup::Priora || Id==PosadkaLineup::Kalina ||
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
