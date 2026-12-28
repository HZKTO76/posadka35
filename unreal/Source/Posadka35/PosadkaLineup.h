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
inline constexpr std::array<Model,24> Cars{{
    {PosadkaDrive::Fleet[0],0,0,-1,""},
    {PosadkaDrive::Fleet[1],1,1,-1,"ТАЗ 2106 «Шестёрка»"},
    {PosadkaDrive::Fleet[2],2,2,-1,""},
    {PosadkaDrive::Fleet[3],3,3,-1,"ТАЗ 2114 «Торпеда»"},
    {{"partner",1090,98,1.50,2.492,.285,52,1.,true},4,4,-1,"ТАЗ 2170 «Приора»"},
    {{"granit",1080,81,1.5,2.47,.285,46,.98,true},5,5,-1,"ТАЗ 1118 «Калина»"},
    {PosadkaDrive::Fleet[6],6,6,-1,"ТАЗ 2110 ДПС"},
    {{"vaz2111",1040,89,1.50,2.492,.285,48,.98,true},4,4,0x476772,"ТАЗ 2111 «Универсал»"},
    {{"natasha",990,76,1.50,2.46,.285,43,.95,true},2,2,0x93263b,"ТАЗ 2108 «Наташа»"},
    {{"vaz2131",1350,80,1.5,2.70,.3432,37,.94,false},1,1,0x86372c,"ТАЗ 2131 «Тайга»"},
    {{"vaz2105",995,69,1.50,2.42,.285,41,.93,false},1,1,0x8b9053,"ТАЗ 2105 «Пятёрка»"},
    {{"vaz2107",1060,75,1.50,2.42,.285,43,.94,false},1,1,0x163959,"ТАЗ 2107 «Семёрка»"},
    {{"vaz2108",915,76,1.50,2.46,.285,45,.98,true},2,2,0xb02126,"ТАЗ 2108 «Зубило»"},
    {{"vaz21099",970,78,1.50,2.46,.285,45,.97,true},4,4,0x464454,"ТАЗ 21099"},
    {{"vaz2110",1020,78,1.50,2.492,.285,47,.99,true},4,4,0x819195,"ТАЗ 2110 «Десятка»"},
    {{"vaz2115",985,78,1.50,2.46,.285,47,1.01,true},4,4,0x274539,"ТАЗ 2115"},
    {{"vaz2112",1060,93,1.50,2.492,.285,51,1.02,true},4,4,0x51334a,"ТАЗ 2112 «Двенашка»"},
    {{"niva",1150,80,1.5,2.20,.3432,38,.92,false},1,1,0x893444,"ТАЗ 21214 «Тайга»"},
    {{"dps_niva",1260,105,1.75,2.20,.3432,43,.98,false},1,1,0xeaeff4,"ТАЗ 21213 ДПС"},
    {{"dps_sport",1190,205,1.80,2.49,.285,68,1.16,true},6,6,0xcdd9e0,"ТАЗ 21106 Спорт ДПС"},
    {{"matiz",806,51,1.50,2.345,.266,40,.925,true},2,2,0xcf1420,"Matiz M150 0.8"},
    {{"vaz2103",965,75,1.50,2.42,.285,42,.93,false},1,1,0x603269,"ТАЗ 2103 «Тройка»"},
    {{"tico",640,41,1.45,2.335,.2604,36,.90,true},2,2,0x579ad6,"Daewoo Tico SX"},
    {{"lanos",1057,86,1.50,2.52,.285,48,.99,true},3,3,0x164939,"Daewoo Lanos 1.5"}
}};
inline constexpr int Count=int(Cars.size());
// Год выбранного референса, а не дебюта семейства или покупки машины.
inline constexpr std::array<int,Count> Year{
    1998,1995,1997,2004,2007,2006,2003,2002,1992,1999,
    1996,2002,1991,1997,2001,2003,2002,2012,2003,2004,2005,1984,1998,1998
};
inline constexpr int Matiz=20, Troyka=21, Tico=22, Lanos=23;
static_assert([]{
    for (int I=0;I<Count;++I)
        if (I==Troyka ? Year[I]!=1984 : (Year[I]<1990 || Year[I]>(I==PosadkaNiva::Model ? 2012 : 2007))) return false;
    return true;
}());
inline constexpr bool Offroad(int Id) { return Id==9 || Id==17 || Id==18; }
inline constexpr int Klassik=1, SamaraBase=2, Torp=3, Priora=4, Kalina=5, Eleven=7, Ten=14, Fifteen=15, Twelve=16;
inline constexpr bool TenFamily(int Id) { return Id==Ten || Id==Eleven || Id==Twelve || Id==Priora; }
inline constexpr bool Rim14(int Id) { return Id==Priora || Id==Twelve; }
inline constexpr bool Samara(int Id) { return Id==SamaraBase || Id==12 || Id==13; }
inline constexpr bool Samara2(int Id) { return Id==Torp || Id==Fifteen; }
inline constexpr bool ClassicSedan(int Id) { return Id==10 || Id==11; }
inline constexpr bool ClassicStyle(int Id) { return Id==Klassik || Id==Troyka || ClassicSedan(Id); }
inline constexpr bool SamaraRim(int Id) { return Samara(Id) || Samara2(Id) || TenFamily(Id) || Id==Kalina; }
// У 2106, 2109, 2114, 2170 и 1118 сменный импорт заменяет исходные точки крепления.
// Производные кузова, включая Tico и Lanos, по-прежнему используют свои панели.
inline constexpr bool SamaraKit(int Id,bool FactoryShell=true)
{
    if (Id==Tico || Id==Lanos) return true;
    if (ClassicStyle(Id)) return Id!=Klassik || FactoryShell;
    return SamaraRim(Id) && (FactoryShell || (Id!=SamaraBase && Id!=Torp && Id!=Kalina && Id!=Priora));
}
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
    if (Id==Kalina)
    {
        auto Body=PosadkaFleet::Detail::Make(L.Id,404.,167.6,150.,32.,100.,
            {202.,83.8,75.},{205.,51.11,63.56},{-205.,70.47,77.18},L.SteeringFirst);
        Body.Driver=L.Driver;
        Body.Pivot=L.Pivot;
        return Body;
    }
    if (Id==Matiz)
    {
        L=PosadkaFleet::Detail::Make("matiz",349.5,149.5,148.5,49,89.5,
            {174.75,79.,75.9},{174,50,74},{-175,61,86},0);
        L.Driver={-1.,-32.,26.}; L.Pivot={39.,-32.,84.};
        L.Extent.Z=60.; L.CenterZ=73.;
    }
    if (Id==Klassik)
    {
        // Ширина по металлу. У стоящей машины учитываем выступы бамперов.
        return PosadkaFleet::Detail::Make(Cars[Id].Spec.Type,426.44,167.12,145.5,26,95,
            {215.,87.8,73.},{218.,53.68,67.},{-216.,50.55,72.13},L.SteeringFirst);
    }
    if (ClassicSedan(Id))
    {
        return PosadkaFleet::Detail::Make(Cars[Id].Spec.Type,Id==10 ? 423.5 : 422.6,166.4,145.5,26,95,
            {215.,86.1,73.},{218.,50.83,66.9},{-213.,55.7,77.06},L.SteeringFirst);
    }
    if (Id==Troyka)
    {
        return PosadkaFleet::Detail::Make(Cars[Id].Spec.Type,411.6,167.094,145.5,26,95,
            {207.2,84.75,73.},{210.2,53.512,67.},{-207.4,55.19,75.12},L.SteeringFirst);
    }
    if (Id==Tico)
    {
        L=PosadkaFleet::Detail::Make("tico",334.,140.,139.5,48.,84.5,
            {167.,70.,69.75},{170.,44.5,62.5},{-170.,58.8,70.},0);
        L.Driver={-2.,-30.,21.}; L.Pivot={38.,-30.,79.};
    }
    if (Id==Lanos)
    {
        L=PosadkaFleet::Detail::Make("lanos",407.4,167.8,143.2,20.,93.,
            {203.7,83.9,71.6},{207.,44.38,60.68},{-207.,65.,76.},0);
    }
    if (Id==Priora)
    {
        auto Body=PosadkaFleet::Detail::Make(L.Id,435.,168.,142.,0,0,
            {218.4,84.,71.},{219.6,67.3,63.85},{-221.4,63.06,72.36},L.SteeringFirst);
        Body.Driver=L.Driver; Body.Pivot=L.Pivot;
        return Body;
    }
    if (TenFamily(Id))
    {
        const bool Hatch=Id==Twelve,Wagon=Id==Eleven;
        const double Height=Wagon ? 146. : Hatch ? 143.5 : 142.;
        auto Body=PosadkaFleet::Detail::Make(L.Id,Wagon ? 428.5 : Hatch ? 417. : 426.5,168.,Height,0,0,
            {Wagon ? 215. : 213.5,84.,Height*.5},{216.5,54.17,65.23},
            {Wagon ? -218. : Hatch ? -206.5 : -216.,69.19,Wagon ? 66.50 : 61.},L.SteeringFirst);
        Body.Driver=L.Driver; Body.Pivot=L.Pivot;
        return Body;
    }
    if (Id==Fifteen)
    {
        auto Body=PosadkaFleet::Detail::Make(L.Id,433.,165.,142.,0,0,
            {218.,82.5,71.},{218.,46.08,62.66},{-221.,56.63,67.24},L.SteeringFirst);
        Body.Driver=L.Driver; Body.Pivot=L.Pivot;
        return Body;
    }
    if (Id==Torp)
    {
        auto Body=PosadkaFleet::Detail::Make(L.Id,412.2,165.,140.2,0,0,
            {215.,82.5,70.1},{218.,46.08,62.66},{-200.2,50.35,70.36},L.SteeringFirst);
        Body.Driver=L.Driver; Body.Pivot=L.Pivot;
        return Body;
    }
    if (Samara(Id))
    {
        const bool Sedan=Id==13;
        const double Length=Sedan ? 420.5 : 400.6;
        auto Body=PosadkaFleet::Detail::Make(L.Id,Length,165.,140.2,0,0,
            {Sedan ? 213. : 207.5,82.5,70.1},{210.5,Sedan ? 49.45 : 47.8,Sedan ? 69.27 : 68.78},
            {Sedan ? -216. : -196.1,Sedan ? 46.60 : 47.67,Sedan ? 65.43 : 65.47},L.SteeringFirst);
        Body.Driver=L.Driver; Body.Pivot=L.Pivot;
        return Body;
    }
    if (Id==19)
    {
        L.Driver.Z-=3; L.Pivot.Z-=3; L.Light.Z-=3; L.Tail.Z-=3; L.CenterZ-=3;
    }
    return L;
}
inline constexpr double WheelScale(int Id) { return Id==Tico ? 26.04/28.08 : Id==Matiz ? 26.6/28.08 : Offroad(Id) ? 34.32/28.08 : 1.; }
// Штатная ширина на профиле исходного меша 178,5 мм.
inline constexpr double WheelWidthScale(int Id)
{
    return Id==Tico ? 13.5/17.85 : Id==Matiz ? 15.5/17.85 :
        TenFamily(Id) || Id==Lanos || Id==Kalina ? 17.5/17.85 : SamaraRim(Id) ? 16.5/17.85 : 1.;
}
// Физические панели 2 и 3 на Tico и хромированные бамперы классики
// обходятся без эмали. Обязательные материалы сверяются также в Coachwork.
inline constexpr bool RequiresEnamel(int Id,int Panel)
{
    return Panel<=1 || Panel>=8 || ((Panel==2 || Panel==3) && Cars[Id].Base!=1 && Id!=Tico);
}
inline constexpr bool DaewooCover(int Id) { return Id==Tico || Id==Lanos; }
inline constexpr bool PressedDisc(int Id) { return DaewooCover(Id) || SamaraRim(Id); }
inline constexpr bool SplitRims(int Id) { return Id==Matiz || Offroad(Id) || PressedDisc(Id); }
inline constexpr bool CustomHubs(int Id) { return Offroad(Id) || SamaraRim(Id) || Id==Matiz || Id==Tico || Id==Lanos; }
inline constexpr PosadkaFleet::Point Hub(int I,int Id=17)
{
    if (Id==Kalina) return {I<2 ? 128. : -119.,(I%2 ? 1 : -1)*(I<2 ? 71.5 : 70.5),28.08};
    if (Id==Priora) return {I<2 ? 130.6 : -118.6,(I%2 ? 1 : -1)*(I<2 ? 70.5 : 69.),28.08};
    if (TenFamily(Id)) return {I<2 ? 130.6 : -118.6,(I%2 ? 1 : -1)*(I<2 ? 70. : 68.5),28.08};
    if (SamaraRim(Id)) return {I<2 ? 129. : -117.,(I%2 ? 1 : -1)*(I<2 ? 70. : 68.5),28.08};
    if (Id==Tico) return {I<2 ? 101.5 : -132.,(I%2 ? 1 : -1)*(I<2 ? 61. : 60.),26.04};
    if (Id==Lanos) return {I<2 ? 119. : -133.,(I%2 ? 1 : -1)*(I<2 ? 70.25 : 71.25),28.08};
    if (Id==Matiz) return {I<2 ? 105.75 : -128.75,(I%2 ? 1 : -1)*(I<2 ? 65.5 : 63.75),26.6};
    const double Extra=Id==9 ? 25. : 0.;
    return {I<2 ? 116.5+Extra : -103.5-Extra,(I%2 ? 1 : -1)*(I<2 ? 71.5 : 70.),34.32};
}
}
