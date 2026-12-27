// Размеры кузова и точки крепления в см UE, X вперёд, Y вправо, Z вверх.
#pragma once
#include <array>
#include <string_view>

namespace PosadkaFleet
{
struct Point { double X,Y,Z; };
inline constexpr const char* SplitName() { return "MI_1_1_SteeringSplit"; }
inline constexpr int SteeringVertices=9360;

struct Layout
{
    const char* Id;
    Point Driver, Pivot; // начало позы drive и центр руля
    Point Extent;        // полуразмеры движущегося кузова
    double CenterZ;
    Point Parked;        // до края бамперов, борта без зеркал и половина высоты крыши
    Point Light, Tail;   // правая сторона, слева меняется знак Y
    float CameraArm, CameraZ;
    double TrafficLength, TrafficWidth; // полуразмеры с запасом в метрах
    int SteeringFirst; // начало вершин руля в исходной секции MI_1
};

namespace Detail
{
// Геометрия из js/car.js (TYPES, seat, sit, wheel). Как у «Сарая», при движении
// оставляем 24 см до низа коробки и не цепляем препятствия накладками и крышей.
constexpr Layout Make(const char* Id,double Length,double Width,double Height,double CabinFront,double Belt,
                      Point Parked,Point Light,Point Tail,int SteeringFirst)
{
    const double HalfZ=(Height-15.-24.)*.5;
    return {Id,{CabinFront-50.,-36.,24.5},{CabinFront-10.,-36.,Belt-5.5},
            {Length*.5-3.,Width*.5-2.,HalfZ},24.+HalfZ,Parked,Light,Tail,
            float(Length*1.25),float(Height-22.),(Length*.5+26.)*.01,(Width*.5+12.)*.01,SteeringFirst};
}

// Порядок vehicles в world.json. Высота на стоянке включает балку ДПС.
// Y/Z — центры вершин правых рассеивателей MI_3 и MI_4, X вынесен
// на 3 см за край меша, чтобы бамперы не перехватывали свет.
inline constexpr std::array<Layout,7> Models{{
    Make("sarai",   416,166,145,26, 95, {216,89,75},   {219,50.2,67.5},{-218.9,61.2,67.7},135990),
    Make("klassik", 412,162,144,26, 95, {217,87,73},   {217.2,53.3,67},{-219.2,59.6,70.9},88146),
    Make("klin",    400,165,139,16, 92, {209,85,70.5}, {208,42.3,56.2},{-211.5,51.3,73.9},87447),
    Make("torp",    414,166,140,20, 93, {216,85,71},   {215,41,60.8},  {-218.5,51.7,73.9},88254),
    Make("partner", 432,168,142,30, 95, {225,87,72},   {224,43.4,61.6},{-227.5,51.8,75.7},87156),
    Make("granit",  424,170,150,32,100, {221,88,76},   {220,44.3,65.6},{-223.5,55.8,75.2},87696),
    Make("dps",     432,170,144,30, 96, {225,88,80.5}, {224,44.3,62.6},{-227.5,52.7,75.7},87294)
}};
}

inline constexpr const Layout& Cabin(int Index)
{
    return Detail::Models[Index>=0 && Index<int(Detail::Models.size()) ? Index : 0];
}

// «Сарай» уже собирается из отдельных деталей. Распознаём только цельные кузова.
inline constexpr int SplitIndex(std::string_view Body)
{
    for (int I=1; I<int(Detail::Models.size()); ++I)
        if (Body==Cabin(I).Id) return I;
    return 0;
}
}
