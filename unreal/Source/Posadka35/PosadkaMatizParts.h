// Панели кузова Matiz, общие для запекания и установки. Индекс варианта
// хранится один раз на всю пару фар или на весь рисунок.
#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <string>
namespace PosadkaMatiz
{
struct Part { const char* Id; int Panel; int Count; };
inline constexpr std::array<Part,7> Parts{{
    {"fbumper",2,6},{"rbumper",3,5},{"spoiler",14,4},
    {"roofRails",0,2},{"headlight",5,2},{"vinyl",1,3},{"lashes",5,5}
}};
using Setup=std::array<int,Parts.size()>;
inline constexpr int PanelCount=15;
// Первые четыре номера панелей и их коды в профиле v3 уже встречаются
// в сохранениях. Контур ресничек и отражатель в меню независимы.
inline constexpr int LampStyle(int Dark,int Lash)
{
    return Lash<=2 ? Dark*3+Lash : 6+Dark*2+(Lash-3);
}
inline constexpr int LampCount=10;
inline constexpr bool DarkLamp(int Style) { return (Style>=3 && Style<=5) || Style>=8; }
inline constexpr int LashType(int Style) { return Style<6 ? Style%3 : 3+Style%2; }
inline constexpr bool LampPanel(int Panel) { return Panel==5 || Panel==6; }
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
// Размеры по наружной кромке в верхнем сечении, см. Проставки на каждую
// сторону привязаны к бамперу соответствующей оси, независимо от комплекта.
inline constexpr double ArchStock=74.75, ArchWide=80.35;
inline constexpr double SpacerFront=5., SpacerRear=6.5;
// Нижний контур по опорным вершинам P35M в диапазоне наклона
// подвески ±0,024 рад. Координаты относительно пола до занижения.
// MatizStyle сверяет все 630 положений с геометрией панелей.
inline double Underbody(int Front,int Rear,double Pitch)
{
    const double Sn=std::sin(Pitch), Cs=std::cos(Pitch);
    const auto Level=[&](double X,double Z){return 26.6+X*Sn+(Z-26.6)*Cs;};
    const double Frame=std::min({Level(-153.31,12.04),Level(-92.5,10.6),
        Level(-55.5,10.6),Level(114.2924,12.3712)});
    double Low=Frame;
    if (Front==2) Low=std::min(Low,Level(166.3641,13.1138));
    if (Front==3) Low=std::min({Low,Level(166.7727,13.1138),Level(168.3609,13.1393)});
    if (Front==TurboFront) Low=std::min(Low,Level(179.38,12.51));
    if (Rear==TurboRear) Low=std::min(Low,Level(-178.2,12.02));
    return Low;
}
inline constexpr bool FrontTrim(int Panel) { return Panel==1 || Panel==8 || Panel==9; }
inline constexpr int Variants(int Panel)
{
    if (LampPanel(Panel)) return LampCount;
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
