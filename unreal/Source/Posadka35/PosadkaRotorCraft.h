// №88. Кабина пилота и пассажира, площадка позади кресел, авионика.
// Статические секции загружаются один раз. Винты имеют собственные оси.
#pragma once
#include "PosadkaRotorCraftPower.h"

namespace PosadkaRotor::Craft
{
namespace Detail
{
namespace Flight=PosadkaBackwater::Set::Detail;

inline void Chairs(Mesh& M)
{
    for (double Y:{0.,62.})
    {
        const auto Seat=M.Vertices.size();
        Flight::PilotSeat(M);
        Yaw(M,Seat,{0.,Y,0.},0.);
        const auto Harness=M.Vertices.size();
        Flight::Belts(M);
        Shell(M,{6.3,2.1,3.4},Axis::Top,4.36,6.61,1.2,.51,Orange,5,.22);
        for (int K=-2;K<=2;++K) Stroke(M,{6.3+K*.79,2.1,4.6},.23,3.91,.07,Carbon);
        Yaw(M,Harness,{19.,Y,72.},0.);
        // Задние карманы, подголовники и крепление лямок к поперечине.
        Shell(M,{-23.,Y,75.},Axis::Face,49.,65.,1.22,5.9,Frame,5,.55);
        Shell(M,{-24.16,Y,67.},Axis::Face,42.1,33.,2.74,3.4,Lining,5,1.07);
        Tube(M,Stitch,.23,7,2.88,{{-26.91,Y-19.,82.},{-26.91,Y-19.,52.},
                                 {-26.91,Y+19.,52.},{-26.91,Y+19.,82.}});
        for (double S:{-1.,1.})
        {
            Tube(M,Steel,.86,10,3.,{{-23.7,Y+S*17.,101.},{-27.4,Y+S*17.,109.},
                                    {-19.,Y+S*17.,116.}});
            Tube(M,Frame,.94,10,0.,{{-15.,Y+S*21.,111.},{-15.,Y+S*21.,130.}});
        }
    }
}

inline void Console(Mesh& M)
{
    Shell(M,{97.,31.,31.},Axis::Face,147.,63.,3.2,7.4,Faceplate,5,1.25);
    Shell(M,{98.,31.,78.},Axis::Face,157.,45.,33.,6.3,Faceplate,6,1.41);
    Shell(M,{65.,31.,79.},Axis::Face,152.,41.,1.24,5.7,Frame,6,.42);
    Shell(M,{77.,31.,100.4},Axis::Top,159.,37.,3.4,5.83,Seal,6,1.38);
    Tube(M,Carbon,1.52,14,8.,{{59.,-47.,92.},{59.,-47.,102.},
                               {59.,109.,102.},{59.,109.,92.}});
    // Дефлекторы обдува стекла. На видимой из носа стороне — люки проводки.
    for (double Y:{-12.,73.})
    {
        Shell(M,{81.,Y,103.76},Axis::Top,35.,7.,.49,2.1,Carbon,4,.18);
        for (int K=-3;K<=3;++K)
            Stroke(M,{81.,Y+K*4.21,104.31},5.8,.72,.17,Frame);
        Shell(M,{97.91,Y,79.},Axis::Back,59.,31.,1.21,3.4,Frame,5,.42);
        for (int K=-4;K<=4;++K)
            Tube(M,Carbon,.91,9,0.,{{99.17,Y+K*4.,71.},{99.17,Y+K*4.,86.}});
        for (double S:{-1.,1.}) for (double Z:{68.,90.})
            Disk(M,{99.41,Y+S*25.,Z},.61,.54,Inox,4);
    }
    for (int K=-1;K<=1;++K) Flight::Gauge(M,K*18.8,90.,K==0 ? 0:K<0 ? 1:2);
    const auto Horizon=M.Vertices.size();
    Flight::Meter(M);
    Yaw(M,Horizon,{60.9,0.,90.},0.);
    for (double Y:{-36.,36.})
    {
        for (double Z:{71.,88.})
        {
            Disk(M,{64.,Y,Z},6.21,1.16,Carbon,8);
            Disk(M,{62.84,Y,Z},5.42,.49,Inox,8);
            Disk(M,{62.44,Y,Z},5.12,.62,Glass,8);
            const auto Mark=[=](double A,double R){return Point{61.61,Y+R*std::sin(A),Z+R*std::cos(A)};};
            for (int K=0;K<22;++K)
            {
                const double A=K*.229-2.38;
                Tube(M,K<18 ? Pearl:Orange,.072,6,0.,{Mark(A,K%3 ? 4.11:3.74),Mark(A,4.62)});
            }
            const double Angle=Z*.37+Y*.25;
            Tube(M,Signal,.13,7,0.,{Mark(Angle,-1.21),Mark(Angle,4.13)});
            Disk(M,{61.7,Y,Z},.61,.31,Inox,4);
        }
    }
    // Гребёнка автоматов и опломбированный пусковой тумблер.
    for (int K=-4;K<=4;++K)
    {
        const double Y=5.57*K;
        Disk(M,{63.9,Y,70.8},1.73,1.43,Inox,5);
        Disk(M,{62.83,Y,70.8},1.34,1.24,Carbon,5);
        Tube(M,Steel,.44,8,0.,{{61.7,Y,70.8},{58.93,Y,71.8}});
        Tube(M,K==-4 ? Port:Pearl,.71,10,0.,{{59.32,Y,71.61},{58.01,Y,72.11}});
        Disk(M,{63.85,Y,76.64},.78,.86,K<1 ? Starboard:Amber,4);
    }
    Tube(M,Orange,.54,9,1.26,{{63.61,-24.56,69.},{57.,-24.56,73.},
                              {57.,-19.96,73.},{63.61,-19.96,69.}});
    Type(M,{63.64,-22.,64.73},U"ПУСК",1.41,Pearl,false);
    Type(M,{63.64,8.,64.73},U"ОГНИ",1.41,Pearl,false);
    // Два канала связи, разъёмы гарнитуры и рукоять на правом борту.
    for (double Z:{73.,89.})
    {
        Shell(M,{63.99,65.,Z},Axis::Face,37.8,14.4,2.18,1.54,Carbon,5,.48);
        Shell(M,{61.87,65.,Z+2.3},Axis::Face,21.,6.4,.74,.94,Glass,5,.29);
        Type(M,{61.02,65.,Z+2.3},Z>80. ? U"125.3":U"118.9",2.41,Phosphor,false);
        Disk(M,{61.11,67.29,Z+1.31},.27,.14,Phosphor,4);
        for (int K=-3;K<=3;++K)
            Shell(M,{61.84,65.+2.95*K,Z-3.76},Axis::Face,2.57,1.71,1.44,.43,
                  K==3 ? Orange:Frame,3,.12);
        for (double S:{-1.,1.})
        {
            const double Y=65.+S*14.21;
            Disk(M,{62.,Y,Z},3.12,1.74,Inox,6);
            Disk(M,{60.31,Y,Z},2.47,2.55,Carbon,6);
            Stroke(M,{57.72,Y,Z+1.07},.14,.24,1.79,Pearl);
        }
    }
    Tube(M,Frame,1.74,12,4.9,{{64.,93.,72.},{51.,93.,72.},{51.,93.,92.},{64.,93.,92.}});
    Tube(M,Seal,1.91,14,0.,{{51.,93.,76.},{51.,93.,88.}});
    for (int K=0;K<6;++K)
        Disk(M,{64.,100.,69.+4.32*K},1.38,1.2,K%2 ? Carbon:Signal,5);
    for (double Y:{-41.,-26.,-10.,10.,26.,43.,86.,101.}) for (double Z:{61.91,97.})
        Disk(M,{63.8,Y,Z},.515,.39,Inox,3);
}

inline void Controls(Mesh& M)
{
    // Две педали направления на параллелограмме.
    for (double S:{-1.,1.})
    {
        const double Y=S*14.8;
        Tube(M,Steel,1.51,12,5.2,{{73.,Y,1.},{73.,Y,14.},{67.,Y,21.}});
        Shell(M,{68.,Y,18.},Axis::Face,15.1,13.6,1.9,2.5,Frame,5,.72);
        for (int K=-3;K<=3;++K)
            Tube(M,Seal,.51,7,0.,{{66.,Y-6.,18.+K*1.56},{66.,Y+6.,18.+K*1.56}});
    }
    // Гофрированный чехол, изогнутая тяга и кнопка тангенты на ручке.
    M.Part({39.,0.,0.},Axis::Top,0.,0.,10,{{0.,8.6,-55.,Steel},{1.5,9.1,7.,Frame},
        {2.2,8.22,72.,Steel},{12.,3.3,44.,Seal},{13.,2.6,66.,Frame}});
    for (int K=0;K<6;++K)
        Tube(M,Carbon,8.81-.89*K,22,0.,{{39.,0.,2.16+K*1.74},{39.,0.,3.14+K*1.74}});
    Tube(M,Frame,1.93,14,8.,{{39.,0.,11.},{43.,0.,61.},{Cyclic.X,Cyclic.Y,66.},{Cyclic.X,Cyclic.Y,77.}});
    M.Part({Cyclic.X,Cyclic.Y,Cyclic.Z},Axis::Top,0.,0.,10,{
        {-12.,2.69,-44.,Titanium},{-9.3,2.84,28.,Frame},{-8.,2.38,37.,Seal},
        {4.,2.43,-14.,Seal},{6.,3.46,-34.,Carbon},{8.8,3.66,18.,Carbon},{10.,2.54,68.,Frame}});
    Shell(M,{Cyclic.X,Cyclic.Y,87.8},Axis::Top,3.4,4.5,1.07,1.23,Port,5,.45);
    Tube(M,Signal,.58,9,1.71,{{35.73,9.,84.},{36.5,9.,81.9},{36.2,9.,79.}});
    // Рычаг общего шага слева от кресла пилота.
    Shell(M,{-12.,-28.,0.},Axis::Top,8.4,19.,49.,2.76,Frame,5,.91);
    Tube(M,Inox,2.31,14,0.,{{-14.,-28.,43.},{2.,-28.,70.}});
    Tube(M,Carbon,2.59,14,2.9,{{.31,-28.,67.},{3.,-28.,72.},{Collective.X+9.,-28.,72.}});
    for (int K=-4;K<=4;++K)
        Disk(M,{Collective.X+1.46*K,Collective.Y,Collective.Z},2.77,.76,Seal,5);
    Shell(M,{Collective.X+7.,-28.,72.},Axis::Back,6.,7.6,5.77,1.61,Carbon,5,.64);
    Tube(M,Signal,1.14,12,0.,{{Collective.X+10.,-28.,75.3},{Collective.X+10.,-28.,76.8}});
}

inline void CabinTrim(Mesh& M)
{
    // Простёганная обивка кормы над противоскользящим покрытием.
    for (int K=-4;K<=4;++K)
    {
        const double Y=31.+K*17.1;
        Shell(M,{-144.2,Y,76.},Axis::Back,17.,143.,3.,3.12,Lining,4,1.21);
        for (double D:{-1.,1.})
            Tube(M,Stitch,.148,6,0.,{{-141.19,Y+D*6.7,6.},{-141.19,Y+D*6.7,146.}});
        for (int J=0;J<4;++J)
            Disk(M,{-140.82,Y,17.+J*36.},.88,.67,Frame,4);
    }
    Shell(M,{-25.,31.,150.6},Axis::Bottom,143.,163.,.84,5.71,Lining,5,.32);
    for (int K=-4;K<=4;++K)
        Tube(M,Stitch,.16,7,0.,{{-76.,31.+K*14.1,149.71},{39.,31.+K*14.1,149.71}});
    Shell(M,{-93.,31.,149.},Axis::Top,146.,82.,2.7,7.,Lining,5,.92);
    Tube(M,Frame,1.28,10,5.9,{{-123.,-35.,147.},{-123.,-35.,140.},
                                {-123.,97.,140.},{-123.,97.,147.}});
    for (double S:{-1.,1.})
    {
        const double Y=31.+S*79.;
        for (double X:{-89.,13.})
        {
            const auto Begin=M.Vertices.size();
            Shell(M,{0.,0.,33.},Axis::Face,91.,61.,2.13,5.54,Lining,5,.93);
            Shell(M,{-2.,0.,53.},Axis::Face,62.,9.,2.58,2.17,Frame,4,1.07);
            Tube(M,Inox,1.12,12,2.94,{{-4.,-13.,54.},{-9.,-13.,54.},
                                        {-9.,13.,54.},{-4.,13.,54.}});
            for (int K=-3;K<=3;++K)
                Tube(M,Stitch,.28,7,0.,{{-2.31,K*10.,12.},{-2.31,K*10.,41.}});
            Yaw(M,Begin,{X,Y+S*2.1,0.},S*90.);
        }
        for (double X:{-125.,-53.})
        {
            Shell(M,{X,Y-S*11.,.02},Axis::Top,6.,9.,.85,1.38,Inox,4,.37);
            Tube(M,Frame,.59,10,1.93,{{X-2.,Y-S*11.,.5},{X-2.,Y-S*11.,3.7},
                                      {X+2.,Y-S*11.,3.7},{X+2.,Y-S*11.,.5}});
        }
        // Козырьки и плафоны.
        Shell(M,{48.,31.+S*32.,148.},Axis::Top,52.,19.,3.52,3.7,Seal,5,1.38);
        Shell(M,{45.,31.+S*32.,147.29},Axis::Top,46.,12.,1.22,3.,SkyTint,4,.48);
        Shell(M,{-24.,31.+S*47.,147.8},Axis::Top,18.,36.,3.66,4.89,Frame,6,1.26);
        Shell(M,{-24.,31.+S*47.,146.6},Axis::Top,13.,28.,1.41,3.2,Lamp,5,.49);
    }
    Shell(M,{18.,31.,146.},Axis::Top,12.,53.,5.3,2.88,Faceplate,5,1.13);
    for (int J=-3;J<=3;++J)
    {
        const double X=18.+6.*J;
        Tube(M,Inox,.48,8,0.,{{X,32.,146.},{X+.72,32.,143.}});
        Tube(M,J< -1 ? Orange:Pearl,.82,9,0.,{{X+.42,32.,143.72},{X+.91,32.,142.43}});
        Tube(M,J<2 ? Starboard:Carbon,.61,8,0.,{{X,28.,145.71},{X,28.,146.11}});
    }
}
}

inline Mesh Part(int I)
{
    Mesh M;
    switch (I)
    {
    case Hull:Detail::Body(M);Detail::Skids(M);break;
    case Interior:Detail::Chairs(M);Detail::Console(M);Detail::Controls(M);Detail::CabinTrim(M);break;
    case Engine:Detail::Turbine(M);break;
    case Main:case Tail:Detail::Propeller(M,I==Tail);break;
    default:break;
    }
    return M;
}
}
