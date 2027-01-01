// №85. Оригинальная дека под две катушки 26,5 см. Пентхаус
// вымышленный. Сантиметры UE, материал MI_1 с покрытием на вершинах.
#pragma once
#include "PosadkaGraceProps.h"
#include "PosadkaPriceCraft.h"

namespace PosadkaGrace::Interior
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Mesh;
using PosadkaStory::Handset::Point;
using PosadkaContract::Set::Detail::Type;
using PosadkaDuet::Set::Detail::Shade;
using PosadkaDuet::Set::Detail::Drapery;
using PosadkaPrice::Desk::Fastener;
constexpr Finish Belt{0x07090a,.69f,.003f},Graphite{0x11181b,.46f,.42f},Smoked{0x131316,.23f,.16f},
    Cement{0x433a36,.83f,.015f},Ally{0xa1a496,.32f,.76f},Plum{0x270a05,.39f,.018f},
    Teak{0x542210,.41f,.012f},Blackout{0x03060e,.91f,.005f},Night{0x0a172f,.91f,0.f},
    Bronze{0xb6894e,.27f,.74f},Warm{0xffc175,.21f,.019f},Window{0xffebae,.49f,.004f},
    Canary{0xffc703,.48f,.015f},Rose{0xd64524,.31f,.01f},Milk{0xe2d4bb,.47f,.015f};

// Шкаф с пластинками и акустика у стены за спинами героев.
inline void HiFi(Mesh& M)
{
    Shell(M,{0.,0.,54.},Axis::Face,162.,93.,43.,2.39,Plum,5,.91);
    for (double Y:{-67.,67.})
        Shell(M,{-22.,Y,.02},Axis::Top,9.,29.,8.,2.,Bronze);
    for (double Z:{14.,55.,98.})
    {
        Shell(M,{-24.,0.,Z},Axis::Top,164.,48.,3.,1.62,Teak,3,.64);
        Stroke(M,{-48.1,0.,Z+2.4},.34,159.,.19,Bronze);
    }
    Noise Spine{8537};
    constexpr Finish Colors[]={Belt,Teak,Milk,Maroon,Graphite,Night,Plum,PosadkaWharf::Decor::Olive};
    for (int K=0;K<2;++K)
    {
        double Y=-77.;
        while (Y<75.)
        {
            const double W=1.1+2.15*Spine.Next(),H=29.+5.2*Spine.Next(),X=-44.1-2.3*Spine.Next();
            const double Z=17.+K*41.;
            Stroke(M,{X+1.94,Y,Z+H*.5},3.88,W-.166,H,Colors[unsigned(Spine.Next()*8.)]);
            if (W>2.4)
            {
                Stroke(M,{X-.08,Y,Z+H*.74},.175,W*.64,4.7,Paper);
                Stroke(M,{X-.08,Y,Z+H*.24},.175,W*.94,.56,Bronze);
            }
            Y+=W;
        }
    }
    M.Part({-24.,0.,101.},Axis::Top,43.,11.,6,{{0.,5.,-74.,Plum},{7.,5.,2.,Teak},
        {7.49,4.71,34.,Bronze},{8.,3.87,76.,Graphite}});
    Shell(M,{-24.,-17.,109.},Axis::Top,30.,30.,1.14,15.,Smoked,13,.21);
    Shell(M,{-24.,-17.,110.14},Axis::Top,9.,9.,.16,4.5,Maroon,9);
    Tube(M,Ally,.46,8,3.,{{-18.,3.,109.},{-18.,3.,115.},{-13.,2.,115.},{-12.,-12.,112.}});
    for (double Y:{-121.,121.})
    {
        Shell(M,{0.,Y,68.},Axis::Face,51.,136.,41.,2.36,Teak,6,.86);
        Plaque(M,{-41.,Y,68.},48.,133.,2.1,1.77,Smoked,4);
        for (double H:{26.,73.,111.})
        {
            const double R=H<100. ? 18.81:10.3;
            M.Part({-43.2,Y,H},Axis::Face,0.,0.,13,{{0.,R,-72.,Trim},
                {2.,R,4.,Ally},{2.49,R-.41,41.,Trim},{2.68,R-1.71,81.,Graphite},
                {3.4,R-2.3,44.,Belt},{3.8,R-2.9,82.,Belt},{3.02,R-3.7,144.,Belt},
                {1.07,R*.34,122.,Graphite},{2.33,R*.319,42.,Belt},{4.8,R*.23,61.,Belt},{5.6,R*.09,81.,Smoked}});
        }
    }
}

inline Mesh Apartment()
{
    Mesh M;
    Stroke(M,{-65.,0.,-5.5},750.,800.,10.,Plum);
    Stroke(M,{-65.,0.,335.},750.,800.,10.,Cement);
    Stroke(M,{-445.,0.,165.},10.,800.,330.,Plum);
    Noise N{8551};
    for (int K=0;K<34;++K)
    {
        const double Y=-388.2+23.53*K;
        double X=-440.;
        while (X<309.)
        {
            const double L=std::min(310.-X,119.+104.*N.Next());
            Stroke(M,{X+L*.5,Y,-.28},L-.113,23.41,.56,Shade(Teak,.44+.36*N.Next()));
            X+=L;
        }
    }
    for (int I=-8;I<=8;++I)
    {
        const double Y=47.*I;
        Shell(M,{-440.,Y,165.},Axis::Back,46.8,322.,2.51,.72,Shade(Teak,.49+.21*N.Next()),2,.37);
        Stroke(M,{-437.31,Y+23.4,165.},.7,.38,314.,Bronze);
    }
    const auto Start=M.Vertices.size();
    HiFi(M);
    Yaw(M,Start,{-436.,0.,0.},180.);
    // Панно над проигрывателем. Русло Кубены собрано из полос латуни.
    const auto Art=M.Vertices.size();
    Shell(M,{0.,0.,0.},Axis::Face,190.,112.,4.,1.3,Bronze,4,.48);
    Plaque(M,{-4.,0.,0.},186.,108.,1.17,.9,Night);
    Disk(M,{-5.17,49.,13.},28.,.76,Plum,16);
    Disk(M,{-5.97,47.,17.},15.,.48,Bronze,16);
    for (int I=0;I<11;++I)
    {
        const double W=1.+I*.27;
        Pen{M,{-6.55-.03*I,0.,-25.+2.4*I}}.Line(I==5 ? 3.:.61,I%3 ? Bronze:Brass,
            {{-89.,-4.},{-69.,-.77*W},{-51.,-6.},{-32.,1.24*W},{-18.,14.4},{-5.,16.+W},
                {7.,12.4},{19.,3.},{28.,-10.+W},{51.,-13.-W},{69.,-10.+W},{89.,-14.}});
    }
    Yaw(M,Art,{-436.,0.,201.},180.);
    for (double S:{-1.,1.})
    {
        Stroke(M,{-65.,405.*S,165.},750.,10.,330.,Cement);
        for (double Z:{6.,314.})
        {
            Stroke(M,{-65.,395.*S,Z},750.,11.,11.,Plum);
            Stroke(M,{-65.,388.9*S,Z+1.},749.,1.6,.97,Bronze);
        }
        for (int I=0;I<47;++I)
        {
            const double X=-434.+I*16.;
            Stroke(M,{X,397.*S,158.},14.74,7.,304.,Shade(Teak,.39+.14*N.Next()));
        }
        for (double Y:{160.,336.})
        {
            Stroke(M,{-65.,Y*S,327.},725.,10.,6.09,Graphite);
            for (int K=0;K<5;++K)
            {
                const double X=-343.+K*142.;
                Shell(M,{X,Y*S,324.},Axis::Bottom,11.,11.,14.,5.5,Graphite,6,.54);
                Shell(M,{X,Y*S,310.},Axis::Bottom,9.9,9.9,.67,4.95,Window,6,.18);
            }
        }
    }
    return M;
}

// Три плана домов и фонари местного переезда. Ночной вид условный,
// без привязки вымышленной квартиры к конкретному дому Харовска.

inline Mesh Skyline()
{
    Mesh M;
    Drapery(M,26,47,[](double U,double V)
    {
        return Point{1910.,9200.*U-4600.,-2400.+5100.*V};
    },[](double U,double V)
    {
        const double Q=std::exp(-362.*(V-.487)*(V-.487));
        return Shade(Finish{0x354c77,.93f,0.f},.18+Q*(.88+.24*std::sin(18.*U)+.12*std::cos(U*37.+V*6.)));
    });
    Noise N{8517};
    // Линия сосен ниже вышек. Случайные скаты и трубы стоят на крышах.
    Drapery(M,480,2,[](double U,double V)
    {
        const double Top=71.+9.*std::sin(22.*U)+6.*std::sin(51.*U)+3.6*std::cos(711.*U)+3.*std::sin(1661.*U);
        return Point{1570.,6800.*U-3400.,-680.+(680.+Top)*V};
    },[](double,double V){return Shade(Blackout,.3+.52*V);});
    constexpr Finish Moon{0x9dbad0,.58f,.005f};
    for (int Row=0;Row<3;++Row)
    {
        const double Span=Row==0 ? 1690.:Row==1 ? 1230.:780.;
        for (double Y=-Span;Y<Span;)
        {
            const double X=1460.-344.*Row+42.*N.Next(),D=116.+98.*N.Next();
            const double H=67.-83.*Row+87.*N.Next(),C=Y+D*.5,B=X-37.;
            const auto F=Shade(Night,.57+.72*N.Next());
            Stroke(M,{X,C,H-132.},74.,D,264.,F);
            Stroke(M,{X,C,H},79.,D+6.,5.,Blackout);
            if (N.Next()<.52)
            {
                Stroke(M,{X,C+14.,H+6.},31.,33.,12.,Graphite);
                Tube(M,Belt,1.08,5,0.,{{X,C+11.,H+12.},{X,C+11.,H+30.}});
                Stroke(M,{X,C+11.,H+30.},.9,12.,.69,Ally);
            }
            for (double T=Y+13.;T<Y+D-9.;T+=21.)
                for (double Z=H-18.;Z>H-136.;Z-=26.)
                {
                    const double Chance=N.Next();
                    if (Chance<.59) continue;
                    const auto Color=Shade(Chance<.69 ? Moon:Chance<.85 ? Warm:Window,.51+.47*N.Next());
                    Stroke(M,{B-.53,T,Z},1.6,12.,12.31,Color);
                    if (Row==2) Stroke(M,{B-1.44,T+1.7,Z},.44,.91,12.4,Blackout);
                }
            Y+=D+7.+42.*N.Next();
        }
    }
    for (int K=-6;K<=6;++K)
    {
        const double Y=75.*K;
        Tube(M,Graphite,1.22,8,0.,{{641.,Y,-173.},{641.,Y,24.}});
        Tube(M,Graphite,1.04,7,3.,{{641.,Y,19.},{641.,Y,27.},{629.,Y,27.}});
        Shell(M,{629.,Y,24.1},Axis::Top,4.,9.,2.93,1.76,Warm,3,.56);
    }
    // Освещённая водонапорная башня и антенны.
    for (double Y:{-433.,625.})
    {
        const Finish Rust{0x3d201a,.86f,.009f};
        M.Part({1120.,Y,-221.},Axis::Top,0.,0.,12,{{0.,26.,-80.,Rust},{369.,22.,0.,Rust},
            {384.,33.,-37.,Graphite},{437.,33.,0.,Rust},{440.,36.,-37.,Graphite},{462.,2.4,59.,Graphite}});
        Tube(M,Belt,.97,6,0.,{{1120.,Y,240.},{1120.,Y,268.}});
        Tube(M,Rose,2.57,8,0.,{{1120.,Y,264.},{1120.,Y,269.}});
        for (int K=-1;K<=1;++K) Stroke(M,{1089.,Y+K*13.,187.},4.,7.,11.,Warm);
    }
    return M;
}

inline Mesh Terrace()
{
    Mesh M;
    PosadkaWharf::Decor::Footing(M);
    Stroke(M,{386.,0.,-12.},152.,800.,16.,Cement);
    for (int I=-23;I<=23;++I)
        Stroke(M,{386.,16.9*I,-3.5},150.,16.58,1.96,Shade(Teak,.45+.03*(I%7)));
    for (int J=-3;J<=3;++J)
    {
        const double Y=131.*J;
        Shell(M,{314.,Y,165.},Axis::Face,6.71,330.,11.6,.91,Graphite,3,.44);
        Stroke(M,{302.,Y,165.},1.37,2.83,330.,Steel);
        for (double S:{-1.,1.}) Stroke(M,{309.,Y+S*3.41,165.},7.,1.1,329.,Belt);
        Tube(M,Steel,1.69,11,0.,{{451.,Y,-3.},{451.,Y,110.}});
        for (double Z:{6.,88.}) Shell(M,{451.,Y,Z},Axis::Top,4.12,4.12,1.8,2.06,Graphite);
    }
    for (double Z:{4.,291.,326.})
    {
        Shell(M,{315.,0.,Z},Axis::Face,790.,7.,12.7,.88,Graphite,4,.61);
        Stroke(M,{302.,0.,Z},1.35,789.,2.14,Steel);
    }
    for (int J=-27;J<=27;++J) Stroke(M,{451.,14.*J,49.},1.71,1.68,78.,Graphite);
    for (double Z:{10.,88.,106.}) Tube(M,Trim,1.79,11,0.,{{451.,-400.,Z},{451.,400.,Z}});
    Tube(M,Teak,3.11,18,0.,{{451.,-400.,111.},{451.,400.,111.}});
    for (double S:{-1.,1.})
    {
        for (double Z:{78.,203.})
            Shell(M,{302.,S*131.,Z},Axis::Face,5.,17.,3.,1.36,Steel,4,.38);
        Shell(M,{301.,S*131.,119.},Axis::Face,4.72,22.,3.17,1.24,Bronze);
        Tube(M,Bronze,1.14,13,4.,{{298.,S*131.,124.},{291.,S*131.,124.},{291.,S*131.,108.}});
        // Плотная ткань собрана у краёв панорамных окон.
        Drapery(M,98,31,[=](double U,double V)
        {
            const double Y=U-.5,A=51.*U+2.*std::cos(1.8*V)+.71*std::sin(6.*U+V);
            const double W=96.-31.*std::exp(-18.*(V-.32)*(V-.32));
            const double F=std::sin(A)+.29*std::sin(2.*A);
            return Point{280.+8.*F,344.*S+Y*W,2.+320.*V+1.37*F};
        },[=](double U,double V)
        {
            const double R=.85+.29*std::sin(51.*U+1.9*std::cos(1.8*V));
            return Shade(V>.30 && V<.35 ? Bronze:Finish{0x34151d,.91f,.002f},R+.14*std::sin(87.*U+V*2.));
        });
    }
    return M;
}

inline Mesh Desk()
{
    Mesh M;
    // Полированный орех, тёмный подстольник, окантовка латунью.
    Shell(M,{68.,0.,89.},Axis::Top,220.,66.,5.9,2.7,Plum,7,.93);
    Shell(M,{68.,0.,91.1},Axis::Top,220.08,66.,.62,2.71,Bronze,6,.17);
    Drapery(M,97,52,[](double U,double V){return Point{36.5+63.*V,215.*U-107.5,95.};},
        [](double U,double V)
    {
        const double A=124.*V+.9*std::cos(26.*U+3.*V)+1.4*std::sin(U*18.-V*6.);
        const double Q=std::exp(-144.*(U-.51)*(U-.51))*.4;
        auto F=Shade(Teak,.72+.12*std::sin(A)+.08*std::sin(A*1.8)+Q);
        F.Rough=float(.33+.048*std::sin(A+U));
        return F;
    });
    for (double S:{-1.,1.})
    {
        const double Y=S*79.;
        Shell(M,{68.,Y,0.},Axis::Top,37.,53.,3.1,2.34,Bronze,5,.41);
        Shell(M,{68.,Y,3.},Axis::Top,38.,54.,86.,2.4,Plum,5,.63);
        for (int J=0;J<4;++J)
        {
            const double Z=15.+20.*J;
            Plaque(M,{41.,Y,Z},34.,18.4,1.01,1.31,Teak);
            Tube(M,Bronze,.63,9,3.,{{40.,Y-6.,Z+2.},{36.,Y-6.,Z+2.},{36.,Y+6.,Z+2.},{40.,Y+6.,Z+2.}});
        }
    }
    Stroke(M,{87.,0.,66.},3.32,125.,46.,Plum);
    // Две коробки с собственными наклейками. Точки красного карандаша
    // показывают начало и конец дубля, жёлтая полоска повторяет метку.
    for (int J=0;J<2;++J)
    {
        const auto Start=M.Vertices.size();
        Shell(M,{0.,0.,0.},Axis::Top,28.3,28.3,2.31,.71,Pine,4,.26);
        Shell(M,{0.,0.,2.3},Axis::Top,28.64,28.64,1.43,.72,J ? Graphite:Plum,4,.24);
        Stroke(M,{1.,0.,3.777},16.,23.,.094,Paper);
        Type(M,{5.5,0.,3.87},J ? U"ПРИЧАЛ  03":U"АРХИВ",1.95,Belt);
        Type(M,{.88,0.,3.87},U"ХАРОВСК",1.44,Belt);
        Pen{M,{-4.,0.,3.85},true}.Line(.14,Vermilion,{{-9.,0.},{9.,0.}});
        Stroke(M,{-8.,-6.,3.792},1.56,11.,.11,Canary);
        Yaw(M,Start,{69.+3.*J,-31.-1.7*J,95.+3.73*J},-10.+15.*J);
    }
    return M;
}

inline Mesh Lighting()
{
    Mesh M;
    for (double Y:{-84.,217.})
    {
        const bool Floor=Y>0.;
        const double X=Floor ? 149.:69.,Z=Floor ? 170.:129.,Base=Floor ? 0.:95.;
        const double R=Floor ? 22.:15.,H=Floor ? 16.:11.,A=Floor ? 17.:12.;
        M.Part({X,Y,Base},Axis::Top,0.,0.,15,{{0.,A-.37,-73.,Belt},
            {.67,A,3.,Graphite},{1.34,A-.43,38.,Bronze},{1.6,A-1.01,63.,Brass},
            {2.7,A-1.46,21.,Graphite},{3.05,A-1.99,55.,Smoked},{3.13,5.,83.,Smoked},
            {3.43,4.91,46.,Bronze},{4.2,4.3,31.,Brass},{5.2,2.74,51.,Bronze},
            {6.,2.18,31.,Brass},{7.,2.03,8.,Bronze},{7.62,1.36,49.,Brass}});
        Tube(M,Bronze,1.29,16,0.,{{X,Y,Base+7.38},{X,Y,Z}});
        M.Part({X,Y,Z-14.},Axis::Top,0.,0.,11,{{0.,2.61,-53.,Graphite},{1.12,2.74,4.,Belt},
            {3.38,2.36,12.,Bronze},{4.1,2.56,19.,Graphite},{5.1,2.49,31.,Window},
            {8.7,4.68,5.,Window},{11.2,4.7,18.,Window},{13.9,2.51,52.,Window},{14.21,.83,81.,Window}});
        for (double S:{-1.,1.})
        {
            // Нитяной абажур, две стороны с различной окраской.
            Drapery(M,136,6,[=](double U,double V)
            {
                const double T=S<0. ? -2.*Pi*U:2.*Pi*U;
                const double D=R*(1.-.29*V)+.44*std::cos(134.*Pi*U)-S*.11;
                return Point{X+D*std::cos(T),Y+D*std::sin(T),Z+H*(2.*V-1.)};
            },[=](double U,double V)
            {
                return Shade(S<0. ? Milk:Window,.72+.28*std::sin(V*Pi)+.11*std::cos(U*Pi*134.));
            });
            const double D=S<0. ? R:R*.71;
            M.Part({X,Y,Z+S*H-.59},Axis::Top,0.,0.,18,{{0.,D+.51,-86.,Brass},
                {.18,D+.67,2.,Bronze},{.91,D+.67,2.,Bronze},{1.11,D+.56,62.,Brass},
                {1.2,D+.44,87.,S<0. ? Window:Milk}});
        }
        Tube(M,Brass,.17,9,0.,{{X,Y+2.14,Z-11.},{X,Y+2.14,Z-H-8.}});
        Shell(M,{X,Y+2.14,Z-H-10.},Axis::Top,1.39,1.39,2.34,.695,Bronze,5,.23);
    }
    Tube(M,Belt,.31,9,3.,{{78.,-84.,97.3},{83.,-90.,95.46},{98.,-94.,95.4},
        {103.,-94.,95.44},{103.,-94.,90.5},{99.,-94.,81.},{94.,-94.,77.}});
    return M;
}

// Головки записи, обводные ролики и шкалы стрелочных индикаторов.

inline void VU(Mesh& M,double Y,double Limit)
{
    Shell(M,{44.3,Y,99.053},Axis::Top,10.4,8.46,.34,.86,Belt,5,.121);
    Shell(M,{44.3,Y,99.386},Axis::Top,9.93,7.98,.13,.71,Steel,5,.052);
    Shell(M,{44.3,Y,99.512},Axis::Top,9.26,7.45,.11,.51,Milk,4,.042);
    for (int K=-9;K<=9;++K)
    {
        const double A=K*.065,C=std::cos(A),S=std::sin(A),R=K%3 ? 6.21:5.83;
        Pen{M,{41.09,Y,99.645},true}.Line(K%3 ? .073:.112,K<6 ? Belt:Rose,
            {{R*S,R*C},{6.73*S,6.73*C}});
    }
    Type(M,{43.94,Y,99.66},U"35",1.03,Belt);
    Pen{M,{41.09,Y,99.682},true}.Line(.128,Rose,{{0.,0.},{6.66*std::sin(Limit),6.66*std::cos(Limit)}});
    Shell(M,{41.09,Y,99.65},Axis::Top,2.8,1.32,.17,.56,Graphite,6,.059);
}

inline void TapeRun(Mesh& M)
{
    // Касательные от видимых пакетов 6,35 мм к крайним обводным роликам.
    // Слева лента сходит, справа наматывается. Рабочая кромка на X53,20.
    constexpr double Radius=1.6;
    constexpr Finish Film{0x381208,.34f,.13f};
    for (bool Right:{false,true})
    {
        const double Y=Right ? 70.:20.,R=Right ? TakeupRadius:SupplyRadius;
        const double SY=Right ? TakeupHub.Y:SupplyHub.Y;
        const double S=Right ? 1.:-1.,D=std::hypot(17.2,9.);
        const double A=std::asin(9./D)-std::asin((R-Radius)/D);
        const double Nx=std::sin(A),Ny=S*std::cos(A);
        const double X1=72.+R*Nx,Y1=SY+R*Ny,X2=54.8+Radius*Nx,Y2=Y+Radius*Ny;
        const double L=std::hypot(X2-X1,Y2-Y1);
        const auto Start=M.Vertices.size();
        Stroke(M,{0.,0.,100.931},L,.033,.635,Film);
        Yaw(M,Start,{.5*(X1+X2),.5*(Y1+Y2),0.},std::atan2(Y2-Y1,X2-X1)*180./Pi);
        M.Part({54.8,Y,99.04},Axis::Top,0.,0.,11,{
            {0.,2.07,-62.,Belt},{.37,2.04,6.,Smoked},{.61,1.71,31.,Steel},
            {1.46,1.73,2.,Ally},{1.61,Radius,29.,Film},{2.23,Radius,0.,Film},
            {2.3,1.72,-44.,Steel},{2.52,1.72,6.,Nickel},{2.59,1.52,65.,Ally},
            {2.68,.93,79.,Steel},{2.71,.76,69.,Nickel}});
        Fastener(M,54.8,Y,101.74,.55);
    }
    Stroke(M,{53.2,45.,100.931},.033,50.,.635,Film);
    for (double Y:{31.,55.})
    {
        Shell(M,{54.33,Y,99.05},Axis::Top,3.6,2.2,2.83,.71,Nickel,6,.17);
        Stroke(M,{54.34,Y,101.886},1.37,2.64,.018,Graphite);
        Fastener(M,54.36,Y,101.89,.36);
    }
    Shell(M,{55.48,43.,99.05},Axis::Top,17.6,4.4,2.92,.83,Graphite,6,.24);
    Shell(M,{55.48,43.,101.96},Axis::Top,16.59,3.84,.14,.6,Bronze,5,.046);
    Type(M,{55.48,43.,102.13},U"ХАРОВСК",1.58,Smoked);
    for (double Y:{35.67,50.33}) Fastener(M,55.48,Y,102.12,.33);
    // Неподвижный латунный указатель останавливается перед ободом.
    M.Part({56.7,61.,99.04},Axis::Top,0.,0.,9,{{0.,1.14,-77.,Belt},{.3,1.16,6.,Graphite},
        {2.82,.86,2.,Steel},{3.01,.78,41.,Ally}});
    const auto Tip=M.Vertices.size();
    Shell(M,{57.03,61.,102.04},Axis::Top,2.18,2.92,.25,.297,Bronze,6,.083);
    for (auto I=Tip;I<M.Vertices.size();++I)
    {
        auto& V=M.Vertices[I];
        const double H=.083+.328*(58.5-V.Position[0]),Y=V.Position[1]-61.;
        V.Position[1]=float(61.+Y*H);
        const auto N=Unit({V.Normal[0]+.328*Y*V.Normal[1]/H,V.Normal[1]/H,V.Normal[2]});
        V.Normal[0]=float(N.X);V.Normal[1]=float(N.Y);V.Normal[2]=float(N.Z);
    }
    Pen{M,{57.08,61.,102.31},true}.Line(.11,Canary,{{0.,-.72},{0.,1.16}});
    Fastener(M,56.12,61.,102.295,.279);
}

inline void Level(Mesh& M,double Y)
{
    M.Part({44.,Y,99.04},Axis::Top,0.,0.,13,{{0.,2.66,-69.,Belt},{.17,2.66,2.,Smoked},
        {.24,2.58,54.,Steel},{.29,2.29,82.,Nickel},{.43,2.17,37.,Graphite},
        {2.37,2.12,1.,Graphite},{2.57,2.02,61.,Nickel},{2.68,1.82,79.,Ally}});
    for (int I=0;I<32;++I)
    {
        const double A=I*Pi/16.,X=44.+2.14*std::cos(A),B=Y+2.14*std::sin(A);
        Tube(M,Smoked,.101,6,0.,{{X,B,99.51},{X,B,101.35}});
    }
    Pen{M,{44.,Y,101.75},true}.Line(.22,Belt,{{-.07,.29},{-.67,1.63}});
    for (int I=-8;I<=8;++I)
    {
        const double A=.31*I,R=I%4 ? 3.02:3.24;
        Pen{M,{44.,Y,99.082},true}.Line(.111,Paper,{{2.79*std::sin(A),2.79*std::cos(A)},
            {R*std::sin(A),R*std::cos(A)}});
    }
}

inline Mesh Machine()
{
    Mesh M;
    for (double Y:{13.,77.}) for (double X:{39.,88.})
        Shell(M,{X,Y,95.},Axis::Top,3.76,3.76,.41,1.88,Belt,7,.14);
    Shell(M,{63.5,45.,95.41},Axis::Top,73.5,54.57,1.06,1.62,Steel,6,.31);
    Shell(M,{63.5,45.,96.46},Axis::Top,73.1,54.18,.34,1.57,Belt,6,.12);
    Shell(M,{63.5,45.,96.78},Axis::Top,74.,55.,2.28,1.94,Graphite,7,.28);
    for (double Y:{9.61,80.39})
    {
        Shell(M,{63.5,Y,95.31},Axis::Top,3.19,54.77,4.1,1.38,Teak,5,.57);
        for (double X:{39.,88.}) Fastener(M,X,Y,99.412,.49);
    }
    for (int J=0;J<25;++J)
        Plaque(M,{36.139,23.4+J*1.8,97.86},.63,1.52,.121,.296,Belt,3);
    for (double Y:{14.,76.}) for (double X:{38.,88.}) Fastener(M,X,Y,99.061,.479);
    for (double Y:{29.,61.})
    {
        M.Part({72.,Y,99.05},Axis::Top,0.,0.,17,{{0.,11.9,-90.,Belt},{.32,11.9,4.,Graphite},
            {.51,11.6,57.,Trim},{.54,8.2,90.,Graphite},{.75,4.11,71.,Smoked},{1.12,3.41,21.,Trim}});
    }
    // У клавиши верх плоский. Галтель и паз расположены ниже пальцев.
    Shell(M,{44.,61.,99.05},Axis::Top,8.62,8.62,.112,.98,Steel,7,.041);
    Shell(M,{44.,61.,99.15},Axis::Top,8.25,8.25,.095,.94,Belt,6,.034);
    Type(M,{49.4,61.,99.08},U"СТОП",1.34,Milk);
    for (int I=0;I<2;++I)
    {
        const double Y=41.42+I*7.24;
        Shell(M,{44.,Y,99.05},Axis::Top,6.66,6.95,.102,.84,Belt,6,.037);
        Shell(M,{44.,Y,99.15},Axis::Top,5.82,6.18,.81,.77,I ? Rose:Ally,6,.29);
        Type(M,{49.4,Y,99.09},I ? U"ЗАПИСЬ":U"ПУСК",1.02,Milk);
    }
    VU(M,19.83,-.34);VU(M,31.11,.24);
    Level(M,71.64);
    TapeRun(M);
    // Провод выходит сзади через ступенчатую резиновую муфту.
    Tube(M,Graphite,.72,13,0.,{{90.7,76.,97.28},{94.,76.,97.28}});
    Tube(M,Belt,.36,9,4.,{{93.9,76.,97.28},{100.,78.,97.28},{104.,81.,95.8},
        {104.,81.,87.},{101.,79.,79.},{85.,77.,72.}});
    return M;
}

// Профиль от внутренней кромки к внешней и обратно. Отдельное
// кольцо с фасками оставляет просветы между тремя изогнутыми спицами.
inline void Rim(Mesh& M,double R,double Z,double B,double H,Finish F)
{
    struct Edge {double Rad,Height,Tilt;};
    const double L=std::min(B*.2,H*.22);
    const Edge Profile[]={
        {-B+L,0.,-90.},{-B,-L,-178.},{-B,-H+L,-181.},{-B+L,-H,-267.},
        {0.,-H,-270.},{L,-H+L,-357.},{L,-L,-361.},{0.,0.,-450.},{-B+L,0.,-450.}};
    constexpr unsigned Count=96;
    const auto Begin=Mesh::Index(M.Vertices.size());
    for (unsigned J=0;J<std::size(Profile);++J)
    {
        const auto [Q,D,T]=Profile[J];
        const double A=-T*Pi/180.;
        for (unsigned I=0;I<Count;++I)
        {
            const double U=I*2.*Pi/Count,C=std::cos(U),S=std::sin(U);
            M.Add({(R+Q)*C,(R+Q)*S,Z+D},{C*std::cos(A),S*std::cos(A),std::sin(A)},F);
            if (!J) continue;
            const auto K=Begin+J*Count+I,N=Begin+J*Count+(I+1)%Count;
            M.Indices.insert(M.Indices.end(),{K-Count,N,N-Count,N,K-Count,K});
        }
    }
}

inline void Spokes(Mesh& M,double Z)
{
    Rim(M,13.21,Z,1.95,.22,Ally);
    Rim(M,13.04,Z+.027,.071,.03,Steel);
    Rim(M,11.52,Z+.027,.09,.03,Nickel);
    M.Part({0.,0.,Z-.211},Axis::Top,0.,0.,19,{{0.,5.1,-88.,Trim},{.049,5.16,-9.,Steel},
        {.145,5.16,3.,Nickel},{.21,5.04,77.,Ally}});
    for (int J=0;J<3;++J)
    {
        const auto K=M.Vertices.size();
        Shell(M,{-8.,0.,Z-.203},Axis::Top,3.39,7.83,.189,1.23,Ally,8,.071);
        for (double S:{-1.,1.})
            Pen{M,{0.,0.,Z+.006},true}.Line(.071,Steel,{{S*1.38,-10.99},{S*1.41,-9.3},
                {S*1.41,-6.21},{S*1.22,-5.21}});
        Fastener(M,-4.32,0.,Z,.272);
        Yaw(M,K,{},120.*J);
    }
}

inline Mesh Spool(bool Right)
{
    Mesh M;
    // Две штампованные щёки отделены от пакета магнитной ленты.
    Spokes(M,.39);
    Spokes(M,2.1);
    const double R=Right ? TakeupRadius:SupplyRadius;
    const Finish Oxide{0x34100b,.35f,.072f};
    M.Part({0.,0.,.395},Axis::Top,0.,0.,24,{{0.,4.87,-58.,Ebony},{.17,4.91,11.,Belt},
        {.21,R,-83.,Oxide},{1.16,R,0.,Oxide},{1.19,4.86,89.,Oxide},{1.52,4.86,12.,Panel}});
    Drapery(M,74,19,[=](double U,double V)
    {
        const double Q=4.92+(R-4.92)*V;
        return Point{Q*std::cos(2.*Pi*U),Q*std::sin(2.*Pi*U),1.59+.003*std::sin(62.*V)};
    },[=](double,double V){return Shade(Oxide,.94+.33*std::cos(47.*V));});
    M.Part({0.,0.,2.1},Axis::Top,0.,0.,18,{
        {0.,3.98,-69.,Trim},{.14,4.02,0.,Nickel},{.26,3.79,60.,Steel},{.29,3.48,87.,Nickel},
        {.33,3.37,31.,Graphite},{.67,3.32,6.,Smoked},{.74,3.18,77.,Belt},{.75,2.84,74.,Graphite},
        {.79,2.56,79.,Steel},{.82,2.44,85.,Ally},{.86,1.27,69.,Steel},{1.,.96,59.,Belt},
        {1.72,.96,0.,Graphite},{1.79,.85,71.,Nickel}});
    for (int I=0;I<36;++I)
    {
        const double A=I*Pi/18.,C=std::cos(A),S=std::sin(A);
        Tube(M,Panel,.082,6,0.,{{3.35*C,3.35*S,2.47},{3.31*C,3.31*S,2.73}});
    }
    Shell(M,{0.,0.,3.84},Axis::Top,3.31,.87,.49,.37,Graphite,8,.15);
    Type(M,{-1.81,0.,2.972},U"35",.9,Belt);
    if (Right)
    {
        // Полоска жёлтого скотча завёрнута за край правой щеки.
        Shell(M,{-10.15,0.,2.15},Axis::Top,1.52,6.17,.054,.084,Canary,3,.026);
        Stroke(M,{-13.247,0.,2.051},.052,1.52,.297,Canary);
        Pen{M,{-11.74,0.,2.215},true}.Line(.123,Belt,{{.41,.52},{0.,-.44},{-.41,.52}});
        Pen{M,{-9.24,0.,2.215},true}.Line(.14,Belt,{{0.,-1.45},{0.,1.46}});
    }
    return M;
}
}
