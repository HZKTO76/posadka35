// №22. Кассета гидроборта и удерживающая стропа. Геометрия не меняется
// на такте. Секции в системе кузова, ремень в координатах исходной сумки.
#pragma once
#include "PosadkaMedicVan.h"

namespace PosadkaMedic
{
// Поверхность качения Z=0. Два бортика за габаритом бамперов каталки.
// Для уборки при открытых дверях опустить до Z=54 и сдвинуть под пол
// по X от 0 до −139,79 см одновременно со сложением от 1 до 0,13.
inline Mesh Lift()
{
    using namespace Van;
    Mesh M;
    Shell(M,{-378.5,0.,-2.4},Axis::Top,103.4,323.,2.4,1.63,Trim,4,.46);
    for (double S:{-1.,1.})
    {
        Shell(M,{-378.5,50.16*S,-.32},Axis::Top,3.68,322.6,2.92,1.72,Edge,3,.58);
        Shell(M,{-378.5,45.*S,-3.4},Axis::Top,9.6,304.,1.1,.54,Edge);
        for (double X:{-517.,-441.,-358.,-283.,-228.})
        {
            Shell(M,{X,S*50.16,2.43},Axis::Top,3.39,14.3,.17,.53,Amber,2,.055);
            Shell(M,{X,S*45.63,-.04},Axis::Top,2.93,2.93,.28,1.465,Nickel,2);
        }
        // Рифление вне колеи четырёх роликов.
        for (int I=0;I<22;++I)
        {
            const double X=-528.+I*14.3;
            for (double Y:{14.,40.}) Stroke(M,{X,Y*S,.044},.84,7.,.11,Steel);
        }
    }
    for (int I=1;I<4;++I)
        Stroke(M,{-540.+I*80.75,0.,.023},.47,96.,.051,Edge);
    for (double X:{-536.,-221.})
        for (int I=-5;I<=5;++I)
            Stroke(M,{X,I*8.6,.022},2.,8.54,.049,I%2 ? Amber:Gasket);
    return M;
}

// Неподвижные подпятники в плоскости земли. Масштаб вдоль Z задаёт
// высоту верхних площадок 0..62 см. Убрать перед втягиванием платформы.
inline Mesh Jacks()
{
    using namespace Van;
    Mesh M;
    for (double X:{-480.,-270.}) for (double S:{-1.,1.})
    {
        const double Y=S*41.;
        Shell(M,{X,Y,0.},Axis::Top,18.,26.,2.53,3.6,Gasket,3,.64);
        M.Part({X,Y,0.},Axis::Top,0.,0.,5,{
            {2.5,8.,-72.,Steel},{4.2,7.4,25.,Steel},{5.47,5.8,62.,Edge},
            {25.,5.8,0.,Edge},{26.6,5.6,21.,Band},{28.3,5.6,0.,Band},
            {28.7,5.71,47.,Edge},{30.,5.71,0.,Edge},{30.5,5.07,69.,Nickel},
            {30.59,4.33,90.,Gasket},{31.,3.94,71.,Steel},{54.,3.94,0.,Nickel},
            {54.5,4.52,-50.,Steel},{57.8,4.77,0.,Steel},{58.96,5.31,14.,Edge}});
        Shell(M,{X,Y,58.57},Axis::Top,14.,18.,3.43,1.47,Edge);
        Tube(M,Edge,1.47,10,0.,{{X,0.,5.01},{X,Y,5.01}});
        for (double D:{-1.,1.})
            Shell(M,{X+9.47*D,Y,2.47},Axis::Top,2.95,2.95,.91,1.475,Nickel,2);
    }
    return M;
}

// Satchel и Belt в одном преобразовании. После загрузки pivot
// (−126,5; 53; 32,94), поворот +90°, центр на сиденье правого борта.
inline Mesh Belt()
{
    using namespace Van;
    Mesh M;
    // Обхват поперёк клапана между петлями ручек. Тканая лента
    // с тёмной кромкой и парой усиленных строчек на обоих загибах.
    for (double S:{-1.,1.})
    {
        const double Y=S*6.2;
        const auto Run=[&](double D,double H,double W,Finish F)
        {
            constexpr double Shape[][2]={{-.6,64.67},{-4.13,64.7},{-4.47,66.34},
                {-4.54,75.9},{-4.21,80.32},{-3.38,83.74},{-1.74,85.82},
                {1.4,87.32},{3.42,87.71},{12.58,87.71},{14.6,87.32},{17.74,85.82},
                {19.38,83.74},{20.21,80.32},{20.54,75.9},{20.47,66.34},{20.13,64.7},{16.6,64.67}};
            for (int I=0;I<18;++I)
            {
                const auto& A=Shape[std::max(0,I-1)];
                const auto& B=Shape[std::min(17,I+1)];
                const Point N=Unit({A[1]-B[1],0.,B[0]-A[0]});
                const auto K=Mesh::Index(M.Vertices.size());
                for (double Fwd:{-1.,1.})
                    M.Add({Shape[I][0]+H*N.X,Y+D+Fwd*W*.5,Shape[I][1]+H*N.Z},N,F);
                if (I) M.Indices.insert(M.Indices.end(),{K-2,K-1,K,K-1,K+1,K});
            }
        };
        Run(0.,0.,3.6,Gasket);
        Run(0.,.06,3.24,Band);
        for (double D:{-1.24,1.24}) Run(D,.102,.12,Lower);
        Shell(M,{-4.32,Y,75.1},Axis::Face,5.76,6.82,1.29,.86,Edge,3,.41);
        Shell(M,{-5.55,Y,75.1},Axis::Face,3.92,3.49,.4,.46,Scarlet);
        for (double Z:{72.47,77.74}) Shell(M,{-5.56,Y,Z},Axis::Face,4.24,.44,.26,.21,Nickel,2);
    }
    return M;
}
}
