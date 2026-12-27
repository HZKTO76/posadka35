// Багажное отделение 2111. Полка и накладки отбортовки остаются в
// кузове. Рама стекла, ручка и внутренняя карта принадлежат двери.
#pragma once
#include "P35ElevenTail.h"

namespace PosadkaBake::Eleven
{
constexpr Finish Moulding{0x24272a,.69f,.025f},Cloth{0x292c30,.92f,.016f},
    Latch{0x62656b,.31f,.78f},Casing{0x0e1013,.62f,.05f};

// Малые скруглённые детали обивки. Оси основания вдоль X и Y.
inline void Block(FRefinedSection& Trim,V3 Center,V3 Radius,Finish F)
{
    Grid(Trim,32,12,[&](double U,double V)
    {
        const double A=2.*std::numbers::pi*U,B=(V-.5)*3.14159;
        const auto Flat=[](double T){return std::copysign(std::pow(std::abs(T),.29),T);};
        const double S=Flat(std::cos(B));
        return Detail({Center.X+Radius.X*S*Flat(std::cos(A)),Center.Y+Radius.Y*S*Flat(std::sin(A)),
                       Center.Z+Radius.Z*Flat(std::sin(B))},F);
    });
}

inline void Luggage(FRefinedSection& Trim)
{
    // Под ковролином находится штатная ниша пола. Высота выбрана по
    // верхней точке запасного колеса, закладные остаются под покрытием.
    Grid(Trim,72,26,[](double U,double V)
    {
        const double X=-106.-92.*V;
        return Detail({X,102.*(U-.5),56.6+.068*std::cos(36.*std::numbers::pi*U)},Cloth);
    });
    Block(Trim,{-105.,0.,72.4},{3.4,56.,19.3},Felt);
    Block(Trim,{-108.36,10.57,74.2},{.17,.18,17.8},Casing);
    // Подъёмный хлястик крышки ниши запасного колеса.
    Block(Trim,{-187.74,0.,56.79},{3.26,2.35,.22},Casing);
    Block(Trim,{-188.05,0.,57.01},{2.66,1.78,.11},Moulding);
    // Съёмный настил и его боковые опоры. Скруглённая задняя кромка
    // не заходит на внутреннюю обивку поднятой или закрытой двери.
    Grid(Trim,48,18,[](double U,double V)
    {
        const double A=2.*U-1.,X=std::lerp(-103.,-189.1+2.2*A*A,V);
        return Detail({X,52.7*A,92.1-1.4*V+.085*std::cos(12.*std::numbers::pi*V)},Cloth);
    });
    Grid(Trim,48,8,[](double U,double V)
    {
        const double B=(2.*U-1.),A=std::numbers::pi*V;
        return Detail({-189.1+2.2*B*B-1.18*std::sin(A),52.7*B,89.605+1.18*std::cos(A)},Felt);
    },true);
    for (int S:{-1,1})
    {
        Grid(Trim,30,13,[&](double U,double V)
        {
            const double X=-103.-89.*U,A=std::sin(V*std::numbers::pi);
            const double Y=std::lerp(48.3,53.,V)-2.*A*(1.-Step(132.,162.,-X));
            return Detail({X,S*Y,55.6+35.6*V},Felt);
        },S>0);
        Grid(Trim,30,8,[&](double U,double V)
        {
            const double X=-100.-92.*U;
            return Detail({X,S*(52.5+15.2*V),90.47-1.22*U+7.14*V*V},Moulding);
        },S>0);
        Grid(Trim,30,4,[&](double U,double V)
        {
            const double X=-100.-90.*U;
            const double Z=97.61-1.22*U;
            const double Top=101.8-3.04*Step(111.,185.,-X);
            return Detail({X,S*(67.7+3.61*V),std::lerp(Z,Top,V)},Casing);
        },S>0);
        Block(Trim,{-145.,S*52.7,89.07},{44.7,1.32,1.65},Casing);
        Block(Trim,{-161.,S*49.84,72.6},{18.9,1.7,11.9},Casing);
        Block(Trim,{-161.,S*48.11,72.5},{18.2,.37,11.26},Moulding);
        Block(Trim,{-161.,S*47.70,80.54},{2.6,.26,.76},Rubber);
        Block(Trim,{-127.91,S*48.27,72.4},{7.3,1.45,8.1},Casing);
        for (int J=0;J<7;++J)
            Block(Trim,{-127.91,S*46.88,67.9+J*1.56},{5.8,.26,.34},Moulding);
        // Внутренняя грань стойки и резиновый контур проёма у фонаря.
        Grid(Trim,9,21,[&](double U,double V)
        {
            const auto P=Tail(S*Corner,46.2+53.12*V);
            const double X=std::lerp(P.X+2.1,-187.6,U);
            return Detail({X,S*std::lerp(std::abs(P.Y),48.6+4.25*V,Step(0.,.53,U)),P.Z},U<.12 ? Rubber : Casing);
        },S<0);
        Grid(Trim,7,30,[&](double U,double V)
        {
            const auto P=PanePoint(S,V);
            const double T=std::sin(U*std::numbers::pi);
            return Detail({P.X+2.7+2.8*U,S*(std::abs(P.Y)+.82-3.14*T),P.Z-1.57*T},U<.43 ? Rubber : Moulding);
        },S<0);
    }
    // Порог с канавками против скольжения, две заглушки и ответная
    // петля замка. Дальний край уходит за горизонтальную полку бампера.
    Grid(Trim,96,14,[](double U,double V)
    {
        constexpr double X[]={-194.,-196.,-197.,-197.55,-198.,-199.,-199.95,-200.8,-201.,-201.3,-201.45,-202.,-202.7,-203.,-203.2};
        constexpr double Z[]={56.58,56.82,57.,57.12,57.12,57.03,56.9,56.61,56.23,55.38,51.3,48.,46.2,45.,43.};
        const auto J=std::lround(V*14.);
        const double A=U*2.-1.,Flute=std::cos(U*72.*std::numbers::pi);
        return Detail({X[J]+.95*A*A,55.53*A,Z[J]+(J>1 && J<8 ? .12*Flute : 0.)},J>10 ? Rubber : Moulding);
    });
    Grid(Trim,48,4,[](double U,double V)
    {
        const double A=2.*U-1.;
        return Detail({-203.1+1.37*A*A+2.4*V,55.3*A,46.86-4.83*V},Casing);
    },true);
    Block(Trim,{-198.27,0.,56.73},{1.93,3.78,.48},Rubber);
    for (int S:{-1,1})
    {
        Block(Trim,{-198.86,S*43.,57.12},{.82,1.04,.12},Casing);
        Block(Trim,{-198.75,S*1.72,57.99},{.37,.35,1.15},Latch);
    }
    Block(Trim,{-198.75,0.,59.05},{.37,1.94,.33},Latch);
}

inline void InnerDoor(FRefinedSection& Trim)
{
    for (int S:{-1,1})
    {
        // Рама огибает стекло непрерывно от козырька до нижней панели.
        Grid(Trim,8,36,[&](double U,double V)
        {
            const auto P=PanePoint(S,V);
            constexpr double X[]={.12,.25,1.27,2.04,2.35,2.18,1.17,.42,.25};
            constexpr double Y[]={0.,.36,.34,-.18,-1.34,-2.14,-2.76,-2.8,-2.4};
            const auto I=std::lround(8.*U);
            return Detail({P.X+X[I],P.Y+S*Y[I],P.Z-.68*U},I>5 ? Seal : Casing);
        },S>0);
    }
    Grid(Trim,60,8,[](double U,double V)
    {
        const auto P=PanePoint(2.*U-1.,1.);
        return Detail({P.X+2.84*V-.04,P.Y*(1.-.032*V),P.Z+.32-.57*V},Casing);
    },true);
    Grid(Trim,50,18,[](double U,double V)
    {
        const double A=2.*U-1.;
        const auto P=PanePoint(A,1.);
        const double Y=A*std::lerp(53.81,61.86,Step(81.,99.,47.+52.*V));
        const double X=std::lerp(-202.15+3.54*A*A,P.X+2.76,V)-.75*std::sin(V*std::numbers::pi);
        return Detail({X,Y,std::lerp(47.,P.Z,V)},Moulding);
    });
    for (int S:{-1,1})
    {
        Block(Trim,{-200.96,S*5.9,60.5},{1.31,.78,1.52},Casing);
        for (double H:{56.,79.,92.})
            Block(Trim,{-198.62+(H-56.)*.065,S*50.,H},{.58,.65,.62},Casing);
    }
    Block(Trim,{-199.84,0.,60.5},{.55,6.53,.72},Rubber);
    Block(Trim,{-202.46,0.,48.98},{.88,3.66,1.81},Casing);
}
}
