// Вариант имеет собственный профиль, кузов и параметры. Source — набор
// исходных панелей в PosadkaData, Base — комплект механики и штатных колёс.
#pragma once
#include "PosadkaCabin.h"
#include "PosadkaFleet.h"
#include "PosadkaNivaParts.h"

namespace PosadkaLineup
{
struct Model
{
    PosadkaDrive::StockSpec Spec;
    int Source, Base, RGB;
    const char* Name;
};
inline constexpr int Original=int(PosadkaDrive::Fleet.size());
inline constexpr std::array<Model,21> Cars{{
    {PosadkaDrive::Fleet[0],0,0,-1,""},
    {PosadkaDrive::Fleet[1],1,1,-1,""},
    {PosadkaDrive::Fleet[2],2,2,-1,""},
    {PosadkaDrive::Fleet[3],3,3,-1,"ТАЗ 2114 «Торпеда»"},
    {PosadkaDrive::Fleet[4],4,4,-1,"ТАЗ 2170 «Приора»"},
    {{"granit",1080,81,1.5,2.47,.285,46,.98,true},5,5,-1,"ТАЗ 1118 «Калина»"},
    {PosadkaDrive::Fleet[6],6,6,-1,"ТАЗ 2110 ДПС"},
    {{"vaz2111",1040,89,1.50,2.49,.285,48,.98,true},3,3,0x476772,"ТАЗ 2111"},
    {{"natasha",990,76,1.50,2.46,.285,43,.95,true},2,2,0x93263b,"ТАЗ 2108 «Наташа»"},
    {{"vaz2131",1350,80,1.5,2.70,.3432,37,.94,false},1,1,0x86372c,"ТАЗ 2131 «Тайга»"},
    {{"vaz2105",995,69,1.50,2.42,.285,41,.93,false},1,1,0x8b9053,"ТАЗ 2105 «Пятёрка»"},
    {{"vaz2107",1060,75,1.50,2.42,.285,43,.94,false},1,1,0x163959,"ТАЗ 2107 «Семёрка»"},
    {{"vaz2108",915,76,1.50,2.46,.285,45,.98,true},2,2,0xb02126,"ТАЗ 2108 «Зубило»"},
    {{"vaz21099",970,78,1.50,2.46,.285,45,.97,true},4,4,0x464454,"ТАЗ 21099"},
    {{"vaz2110",1010,81,1.50,2.49,.285,47,.99,true},4,4,0x819195,"ТАЗ 2110 «Десятка»"},
    {{"vaz2115",1000,81,1.50,2.46,.285,47,1.01,true},4,4,0x274539,"ТАЗ 2115"},
    {{"vaz2112",1060,93,1.50,2.49,.285,51,1.02,true},3,3,0x51334a,"ТАЗ 2112"},
    {{"niva",1150,80,1.5,2.20,.3432,38,.92,false},1,1,0x893444,"ТАЗ 21214 «Тайга»"},
    {{"dps_niva",1260,105,1.75,2.20,.3432,43,.98,false},1,1,0xeaeff4,"ТАЗ 21213 ДПС"},
    {{"dps_sport",1190,205,1.80,2.49,.285,68,1.16,true},6,6,0xcdd9e0,"ТАЗ 21106 Спорт ДПС"},
    {{"matiz",806,51,1.50,2.345,.266,40,.925,true},2,2,0xcf1420,"Matiz M150 0.8"}
}};
inline constexpr int Count=int(Cars.size());
// Год выбранного референса, а не дебюта семейства или покупки машины.
inline constexpr std::array<int,Count> Year{
    1998,1995,1997,2004,2007,2005,2003,2002,1992,1999,
    1996,2002,1991,1997,2001,2003,2002,2012,2003,2004,2005
};
static_assert([]{
    for (int I=0;I<Count;++I)
        if (Year[I]<1990 || Year[I]>(I==PosadkaNiva::Model ? 2012 : 2007)) return false;
    return true;
}());
inline constexpr int Matiz=20;
inline constexpr bool Offroad(int Id) { return Id==9 || Id==17 || Id==18; }
inline constexpr PosadkaFleet::Layout Layout(int Id)
{
    auto L=PosadkaFleet::Cabin(Cars[Id].Source);
    if (Offroad(Id))
    {
        L=PosadkaFleet::Detail::Make(Cars[Id].Spec.Type,374,168,164,26,107,
            {187,84,Id==18 ? 88. : 82.},{190,57,81},{-190,63,90},0);
        L.Driver.Z=36.5;
    }
    if (Id==9)
    {
        L.Extent.X+=25.; L.Parked.X+=25.; L.Light.X+=25.; L.Tail.X-=25.;
        L.Driver.X+=25.; L.Pivot.X+=25.; L.TrafficLength+=.25; L.CameraArm+=62.5f;
    }
    if (Id==5)
    {
        L.Extent.X=199.; L.Parked.X=203.; L.Light.X=205.; L.Tail.X=-205.;
        L.Light.Z=68.; L.Tail.Z=77.; L.TrafficLength=2.28;
    }
    if (Id==7)
    {
        L.Extent.X=211.; L.Parked={216.,86.,76.}; L.Light.X=217.; L.Tail.X=-217.;
        L.CameraZ+=9.; L.TrafficLength=2.41;
    }
    if (Id==Matiz)
    {
        L=PosadkaFleet::Detail::Make("matiz",349.5,149.5,148.5,49,89.5,
            {174.75,79.,75.9},{174,50,74},{-175,61,86},0);
        L.Driver={-1.,-32.,26.}; L.Pivot={39.,-32.,84.};
        L.Extent.Z=60.; L.CenterZ=73.;
    }
    if (Id==19)
    {
        L.Driver.Z-=3; L.Pivot.Z-=3; L.Light.Z-=3; L.Tail.Z-=3; L.CenterZ-=3;
    }
    return L;
}
inline constexpr double WheelScale(int Id) { return Id==Matiz ? 26.6/28.08 : Offroad(Id) ? 34.32/28.08 : 1.; }
// Номинальная ширина 155 мм на профиле шириной 178,5 мм в исходном меше.
inline constexpr double WheelWidthScale(int Id) { return Id==Matiz ? 15.5/17.85 : 1.; }
inline constexpr PosadkaFleet::Point Hub(int I,int Id=17)
{
    if (Id==Matiz) return {I<2 ? 105.75 : -128.75,(I%2 ? 1 : -1)*(I<2 ? 65.5 : 63.75),26.6};
    if (Id==5) return {I<2 ? 129.5 : -117.5,(I%2 ? 1 : -1)*(I<2 ? 71.5 : 70.5),28.08};
    const double Extra=Id==9 ? 25. : 0.;
    return {I<2 ? 116.5+Extra : -103.5-Extra,(I%2 ? 1 : -1)*(I<2 ? 71.5 : 70.),34.32};
}
}
