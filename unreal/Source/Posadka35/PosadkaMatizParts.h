// Панели кузова Matiz, общие для запекания и установки. Индекс варианта
// хранится один раз на всю пару фар или на весь рисунок.
#pragma once
#include <array>
#include <string>
namespace PosadkaMatiz
{
struct Part { const char* Id; int Panel; int Count; };
inline constexpr std::array<Part,6> Parts{{
    {"fbumper",2,6},{"rbumper",3,5},{"spoiler",14,4},
    {"roofRails",0,2},{"headlight",5,4},{"vinyl",1,3}
}};
using Setup=std::array<int,Parts.size()>;
inline constexpr int PanelCount=15;
inline constexpr const Part* ForPanel(int Panel)
{
    if (Panel==6) Panel=5;
    if (Panel>=8 && Panel<=13) Panel=1;
    for (const auto& P:Parts) if (P.Panel==Panel) return &P;
    return nullptr;
}
// Крупный рисунок занимает только двери. Капот и крылья остаются штатными.
inline constexpr int Effective(int Panel,int Style)
{
    return Style==1 && (Panel==1 || Panel==8 || Panel==9) ? 0 : Style;
}
// Номер из сохранения остаётся индексом детали. Дополнительные варианты
// для расширителей и воздухозаборника нужны только в каталоге мешей.
inline constexpr int TurboFront=5, TurboRear=4, TurboWing=3;
inline constexpr bool FrontTrim(int Panel) { return Panel==1 || Panel==8 || Panel==9; }
inline constexpr int Variants(int Panel)
{
    if (Panel==0) return 4; // с рейлингами или без, с задними накладками или без
    if (FrontTrim(Panel)) return 5; // варианты 3 и 4 с широким передком
    const auto* Slot=ForPanel(Panel);
    return Slot ? Slot->Count : 1;
}
inline constexpr int WithTrim(int Panel,int Style,int Front,int Rear)
{
    if (Panel==0 && Rear==TurboRear) return 2+Style;
    if (FrontTrim(Panel) && Front==TurboFront) return Style==2 ? 4 : 3;
    return Effective(Panel,Style);
}
inline std::string Asset(int Panel,int Style)
{
    Style=Effective(Panel,Style);
    const auto Base="panel_matiz_"+std::to_string(Panel);
    return Style ? Base+"_style"+std::to_string(Style) : Base;
}
}
