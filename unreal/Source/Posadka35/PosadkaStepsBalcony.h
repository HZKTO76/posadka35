// №29. Открытая галерея «Старлета». Сантиметры UE, шаги к +X.
// Крышка центрального кронштейна под диктофон на Z=104. Диктофон отдельно.
#pragma once
#include "PosadkaStarletCraft.h"

namespace PosadkaSteps::Set
{
using PosadkaStory::Handset::Mesh;
namespace Gallery
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Point;
constexpr Finish Slate{0x20332e,.58f,.14f},Green{0x123b38,.39f,.09f},Chalk{0xb2a586,.83f,.006f},
    Zinc{0x5a625f,.47f,.62f},Peel{0x9e9173,.71f,.04f},Oxide{0x582b15,.89f,.13f},
    Streak{0x44281b,.87f,.006f},Pitch{0x110e0a,.79f,.02f},AmberWood{0x6b371b,.41f,.02f},
    Cedar{0x59321e,.49f,.026f},Heart{0x351b0f,.53f,.014f},Worn{0x875336,.72f,.021f},
    Mist{0x50626a,.19f,.17f},Shade{0x17292f,.14f,.13f},Sun{0xfbd785,.27f,.018f};

// Вдоль наружного края два ряда крепежа. Валик лака и длинные
// волокна разделены у торцов. Верх досок совпадает с точкой шага.
inline void Terrace(Mesh& M)
{
    Stroke(M,{-29.5,0.,-9.},351.,380.,12.,Pitch);
    Stroke(M,{-29.5,0.,-15.},351.,380.,2.1,Zinc);
    Noise N{29038};
    for (int I=-12;I<=12;++I)
    {
        const double Y=15.2*I;
        const int D=int(14.*N.Next());
        const Finish Wood{unsigned(0x382315+D*0x10101),float(.69+.11*N.Next()),.014f};
        Shell(M,{-29.5,Y,-3.2},Axis::Top,14.97,350.95,3.2,.36,Wood,2,.26);
        // Небольшие плашки на поверхности. Контакт стоп остаётся на Z=0.
        const Pen Fibre{M,{-29.5,Y,.013},true};
        for (int J=0;J<13;++J)
        {
            const double U=N.Next()*13.-6.5,V=N.Next()*284.-142.,L=N.Next()*26.+4.;
            const double Warp=.32*std::sin(.034*V+I);
            Fibre.Line(.044+.157*N.Next(),J%4 ? Streak:Cedar,{{U,V-L},{U+Warp,V-.56*L},
                                       {U+Warp*.77,V+.2*L},{U-.09,V+L}});
        }
        for (int J=0;J<3;++J)
        {
            const double U=N.Next()*9.-4.5,V=N.Next()*320.-160.,S=.22+N.Next();
            Fibre.Line(.13,Heart,{{U,V-5.*S},{U+S,V-S},{U+.7*S,V+.9*S},{U,V+4.*S},
                                 {U-.58*S,V+.8*S},{U-.81*S,V-S},{U,V-5.*S}});
            Fibre.Line(.38*S,Pitch,{{U,V-1.42*S},{U+.11,V},{U,V+1.25*S}});
        }
        for (double X:{-200.,136.}) for (double B:{-1.,1.})
            Plaque(M,{X,Y+B*4.18,-.18},.96,.96,.21,.48,Zinc,2,Axis::Top);
    }
    // Коврик у двери не выходит в дорожку героев.
    Shell(M,{-170.,0.,0.},Axis::Top,95.,44.,1.03,1.96,Rubber,3,.27);
    for (int I=-10;I<=10;++I)
        Stroke(M,{-170.+I*1.91,0.,1.07},1.15,88.,.34,Bakelite);
    for (int J=-1;J<=1;++J) Stroke(M,{-170.,34.*J,1.11},41.,1.16,.35,Wire);
}

// Чугунные секции сварены из стоек и гнутых прутьев. Внизу
// пластины с анкерами, под деревом — швеллер с ржавыми кромками.
inline void Railing(Mesh& M,double Half,bool Front)
{
    Noise N{Front ? 3297u:7732u};
    const double Step=Half/2.;
    for (int J=-2;J<=2;++J)
    {
        const double Y=J*Step;
        Shell(M,{0.,Y,.02},Axis::Top,12.5,11.63,1.11,.72,Slate,2,.21);
        for (double S:{-1.,1.}) for (double B:{-1.,1.})
            Tube(M,N.Next()>.56 ? Dull:Zinc,.76,6,0.,{{B*4.1,Y+4.49*S,1.04},{B*4.1,Y+4.49*S,1.92}});
        Shell(M,{0.,Y,1.05},Axis::Top,5.56,5.56,96.4,.58,Green,2,.3);
        for (double Z:{6.,75.,93.})
            Plaque(M,{0.,Y,Z},6.31,6.31,1.6,.44,Slate,2,Axis::Top);
        for (int K=0;K<14;++K)
        {
            const double U=Y+N.Next()*4.-2.,V=2.+N.Next()*91.;
            Pen{M,{-2.8,Y,0.}}.Line(.06+.23*N.Next(),K%3 ? Oxide:Zinc,{{U-Y,V},{U-Y+.13,V+.17+2.6*N.Next()}});
        }
    }
    for (double Z:{12.,73.5})
        Stroke(M,{0.,0.,Z},3.4,2.*Half+2.,3.41,Green);
    for (int I=-2;I<=1;++I)
    {
        const double Y=(I+.5)*Step;
        for (int J=-4;J<=4;++J)
        {
            const double U=Y+J*(Step-7.)/10.;
            Tube(M,Slate,.85,6,0.,{{0.,U,13.62},{0.,U,71.97}});
        }
        // Звезда мотеля на старой накладке и арочные перемычки.
        for (double S:{-1.,1.})
            Tube(M,Green,.9,7,5.1,{{0.,Y+S*32.,74.},{0.,Y+S*22.,91.},{0.,Y+S*9.,91.},{0.,Y+S*5.,81.}});
        Plaque(M,{1.,Y,84.9},16.84,16.84,2.,8.42,Slate,5);
        Plaque(M,{-1.,Y,84.9},14.32,14.32,.38,7.16,Dull,5);
        Plaque(M,{-1.37,Y,84.9},12.92,12.92,.22,6.46,Green,5);
        Pen{M,{-1.64,Y,84.9}}.Star(5.68,Brass);
    }
    const double End=Half+(Front ? 3.:8.13);
    Stroke(M,{0.,0.,98.},5.7,2.*End,2.21,Slate);
    for (double S:{-1.,1.})
    {
        const double Stop=Front ? 11.46:0.;
        const double Span=End-Stop;
        const double Y=S*(End+Stop)*.5;
        Shell(M,{0.,Y,99.},Axis::Top,Span,9.76,4.986,1.3,AmberWood,4,1.09);
        Stroke(M,{-4.85,Y,101.04},.08,Span-2.86,.56,Heart);
        const Pen Top{M,{0.,Y,104.},true};
        for (int J=0;J<(Front ? 97:67);++J)
        {
            const double U=(N.Next()-.5)*(Span-21.),V=N.Next()*7.3-3.65,L=.54+9.*N.Next();
            Top.Line(.042+.11*N.Next(),J%6 ? Cedar:Worn,{{U-L,V+.15},{U,V},{U+L,V+.10}});
        }
        for (int J=0;J<32;++J)
        {
            const double U=(N.Next()-.5)*(Span-12.);
            Pen{M,{-2.87,Y,98.}}.Line(.08+.27*N.Next(),J%4 ? Oxide:Zinc,
                {{U,.58},{U+N.Next()*4.,.36}});
        }
    }
    if (Front)
    {
        // Плоская оцинкованная полка на нагелях, без выступающих винтов.
        Shell(M,{0.,0.,98.81},Axis::Top,24.,24.,5.19,1.16,Cedar,4,.62);
        Shell(M,{0.,0.,102.82},Axis::Top,24.51,24.51,1.18,.97,Zinc,4,.31);
        for (double S:{-1.,1.}) for (double B:{-1.,1.})
            Tube(M,Slate,.89,9,1.55,{{0.,S*2.,86.},{9.*B,S*9.,98.9}});
        for (double Y:{-8.,8.}) Disk(M,{-12.,Y,101.45},.61,.24,Brass,3);
    }
}

// Наружный светильник. Ребристое опаловое стекло, тёмный обод
// и три прутка поверх стекла. Центр источника света впереди решётки.
inline void Lantern(Mesh& M,double Y)
{
    const Point P{-1.,Y,225.};
    M.Part(P,Axis::Face,0.,0.,10,{{0.,8.7,-90.,Rubber},{.43,10.24,-45.,Slate},
        {1.34,10.54,0.,Slate},{2.27,10.04,32.,Green},{2.69,9.44,74.,Dull},
        {3.41,9.48,0.,Green},{4.17,8.64,48.,Green},{4.29,8.33,79.,Brass},
        {5.71,8.13,21.,Porcelain},{7.74,7.32,30.,Sun},{9.42,6.01,47.,Sun},
        {10.52,4.84,55.,Light},{11.18,3.14,73.,Light},{11.63,.89,87.,Light}});
    for (int I=0;I<24;++I)
    {
        const double A=I*Pi/12.;
        const double S=std::sin(A),C=std::cos(A);
        Tube(M,Light,.105,5,0.,{{-5.52,Y+8.28*S,225.+8.28*C},{-8.52,Y+7.41*S,225.+7.41*C}});
    }
    for (double D:{-1.,1.}) Disk(M,{-4.,Y+9.66*D,225.},.59,1.41,Brass,3);
    for (int I=-1;I<=1;++I)
    {
        const double U=Y+4.57*I,H=I==0 ? 9.18:7.97;
        Tube(M,Slate,.34,7,4.33,{{-4.3,U,225.-H},{-14.,U,225.-H+.84},
                                  {-14.,U,225.+H-.84},{-4.3,U,225.+H}});
    }
    Tube(M,Slate,.37,7,4.31,{{-4.24,Y-9.23,225.},{-14.42,Y-8.,225.},
                              {-14.42,Y+8.,225.},{-4.24,Y+9.23,225.}});
}

inline void RoomDoor(Mesh& M)
{
    Shell(M,{0.,0.,107.},Axis::Face,108.,214.,5.8,1.54,Green,3,.42);
    Plaque(M,{-5.77,0.,103.},95.,206.,1.52,.47,Pitch);
    Shell(M,{-7.21,0.,103.4},Axis::Face,93.32,204.6,2.91,.71,Cedar,3,.24);
    for (double H:{49.,154.})
    {
        Shell(M,{-9.98,0.,H},Axis::Face,73.,82.,2.21,1.85,Heart,3,.79);
        Plaque(M,{-12.04,0.,H},69.,78.,.82,1.31,AmberWood,3);
        Shell(M,{-12.77,0.,H},Axis::Face,66.14,75.,.64,1.12,Cedar,3,.23);
        for (double D:{-1.,1.})
            Tube(M,Dull,.88,10,0.,{{-7.24,-47.51,H+28.*D},{-7.24,-47.51,H+28.*D+7.6}});
    }
    Noise N{7324};
    for (int I=0;I<181;++I)
    {
        const double Y=61.*N.Next()-30.5,Z=(I%2 ? 154.:49.)+N.Next()*50.-25.;
        const double L=2.+10.*N.Next();
        Pen{M,{-13.429,0.,0.}}.Line(.064+.19*N.Next(),I%3 ? Heart:AmberWood,
             {{Y,Z-L},{Y+.317,Z-.38*L},{Y+.09,Z+L}});
    }
    // Латунный шильд, винты, глазок и накладной цилиндровый замок.
    Plaque(M,{-13.38,0.,173.},31.,19.3,1.36,2.46,Brass,4);
    Shell(M,{-14.65,0.,173.},Axis::Face,29.4,17.58,.72,2.16,Green,4,.28);
    Pen{M,{-15.43,0.,173.}}.Text(U"35",11.73,Gilt,.066,.146);
    for (double D:{-1.,1.})
    {
        Disk(M,{-15.32,12.68*D,173.},.69,.34,Gilt,3);
        Stroke(M,{-15.683,12.68*D,173.},.081,.89,.14,Dull);
    }
    Disk(M,{-13.31,0.,146.},1.86,1.56,Dull,4);
    Disk(M,{-14.81,0.,146.},1.11,.35,Brass,4);
    Disk(M,{-15.12,0.,146.},.69,.56,Glass,4);
    Shell(M,{-10.01,39.7,100.},Axis::Face,6.9,24.,2.56,3.45,Brass,4,.57);
    Disk(M,{-12.5,39.7,105.},2.06,3.68,Gilt,3);
    Tube(M,Brass,1.16,10,2.91,{{-15.27,39.7,105.},{-19.4,39.7,105.},
                   {-19.4,24.1,105.},{-15.04,23.36,105.}});
    Disk(M,{-12.52,39.7,94.},1.65,1.16,Nickel);
    Stroke(M,{-13.68,39.7,94.},.081,.33,2.1,Felt);
    for (int I=0;I<19;++I)
    {
        const double Y=31.+N.Next()*14.3,Z=93.+N.Next()*15.;
        Pen{M,{-10.154,Y,Z}}.Line(.093+.146*N.Next(),Worn,{{-1.,-.26},{.87,0.}});
    }
    Shell(M,{0.,0.,225.},Axis::Face,90.,16.53,3.9,2.13,Dull,4,.73);
    Shell(M,{-3.72,0.,225.},Axis::Face,88.1,14.64,1.33,1.66,Green,4,.39);
    Pen{M,{-5.11,0.,225.}}.Text(U"СТАРЛЕТ",8.41,Porcelain,.116);
    for (double S:{-1.,1.}) Pen{M,{-5.13,S*36.4,225.}}.Star(4.26,Gilt);
}

// Жатая штора за стеклом, блик на неровном старом окне.
// Интенсивность верхнего отражения зависит от наклона каждой складки.
inline void Glazing(Mesh& M,double Y)
{
    Shell(M,{0.,Y,147.},Axis::Face,98.,132.,4.84,1.14,Green,3,.45);
    Plaque(M,{-4.69,Y,147.},92.,126.,1.69,.69,Pitch);
    for (int I=0;I<4;++I)
    {
        const double Mid=Y+(I%2 ? 1.:-1.)*21.93,Z=I>1 ? 185.:125.;
        const double Span=I>1 ? 15.92:41.92;
        const int Side=I%2 ? 1:-1;
        Stroke(M,{-6.41,Mid,Z},.38,43.,Span*2.+2.,I==2 ? Mist:Shade);
        constexpr int W=31,H=6;
        const auto Wave=[](double U,double V){return 9.74*Pi*U+V*1.48+.69*std::cos(4.*U+2.*V);};
        for (int J=0;J<=H;++J) for (int K=0;K<=W;++K)
        {
            const double U=double(K)/W,V=double(J)/H;
            const double A=Wave(U,V);
            const double B=std::sin(A),L=.5+.5*std::cos(A);
            const double C=std::clamp(.041+.62*U+.074*V+.11*Side,.0,1.);
            const double Lint=(.31+.69*L)*C;
            const auto Tint=unsigned(0x1a242a+0x10000*int(62.*Lint+11.*V)+
                0x100*int(54.*Lint+24.*V)+int(43.*Lint+34.*V));
            const auto Index=Mesh::Index(M.Vertices.size());
            M.Add({-6.97-.35*L,Mid+Side*(U-.5)*42.,Z+(V-.5)*(2.*Span)},
                Unit({-1.,-.19*Side*B,.009*B}),{Tint,.22f,.11f});
            if (!J || !K) continue;
            const auto Prev=Index-W-1;
            if (Side>0) M.Indices.insert(M.Indices.end(),{Prev-1,Prev,Index,Prev-1,Index,Index-1});
            else M.Indices.insert(M.Indices.end(),{Prev-1,Index,Prev,Prev-1,Index-1,Index});
        }
        for (int J=0;J<2;++J)
        {
            const double U=-12.+J*3.+std::sin(Y+I)*3.;
            Pen{M,{-7.38,Mid,Z}}.Line(.21+J*.82,Mist,{{U,-Span*.8},{U+19.,Span*.91}});
        }
    }
    for (double D:{-1.,0.,1.})
    {
        Shell(M,{-6.14,Y+43.64*D,145.},Axis::Face,4.84,122.,3.64,.53,Porcelain,2,.32);
        const double H=D<0 ? 84.:D>0 ? 203.:167.;
        Shell(M,{-6.14,Y,H},Axis::Face,91.5,4.86,3.8,.71,Porcelain,2,.26);
    }
    for (double D:{-1.,1.})
    {
        Tube(M,Nickel,.65,8,1.72,{{-9.71,Y+34.*D,84.},{-13.,Y+34.*D,84.},
                                  {-13.,Y+24.*D,84.},{-9.71,Y+24.*D,84.}});
    }
    Shell(M,{-6.,Y,77.8},Axis::Top,107.,21.7,3.5,1.27,Green,3,.46);
    Stroke(M,{-16.61,Y,79.21},.73,106.,1.02,Zinc);
}

inline void Facade(Mesh& M)
{
    const auto Start=M.Vertices.size();
    Stroke(M,{6.,0.,135.},12.,380.,270.,Chalk);
    Noise N{4583};
    for (double S:{-1.,1.})
    {
        const double Y=S*119.;
        // Тёмная доска по низу фасада, отбеленные солнцем царапины.
        for (int J=0;J<10;++J)
        {
            const double U=S*(58.+13.87*J);
            Shell(M,{.11,U,36.},Axis::Face,13.66,72.,3.04,.88,J%3 ? Green:Slate,2,.5);
            for (int K=0;K<6;++K)
            {
                const double V=U-5.3+10.6*N.Next(),Z=9.+51.*N.Next();
                Pen{M,{-2.956,V,Z}}.Line(.18,K%2 ? Jade:Slate,{{0.,-4.5},{.15,5.8}});
            }
        }
        Stroke(M,{-2.13,Y,71.},4.41,141.,3.64,Slate);
        Stroke(M,{-2.93,Y,8.},3.31,141.5,9.17,Green);
        Glazing(M,Y);
        Lantern(M,61.*S);
        Tube(M,Slate,.52,7,3.8,{{-1.,S*61.,225.},{-1.,S*61.,247.},{-1.,S*176.,247.}});
        for (int J=0;J<8;++J) Disk(M,{0.,S*(73.+14.5*J),247.},1.09,1.78,Green,2);
        // Сливная труба с обжимными муфтами.
        const double U=S*180.;
        Tube(M,Zinc,4.62,16,6.68,{{-7.14,U,-14.},{-7.14,U,249.},{-28.2,U,269.}});
        for (double Z:{21.,96.,209.})
        {
            Tube(M,Slate,5.,16,0.,{{-7.14,U,Z-1.16},{-7.14,U,Z+1.16}});
            Stroke(M,{-4.,U,Z},8.,2.79,3.61,Zinc);
        }
    }
    // Пятна на штукатурке и теневой зазор под свесом крыши.
    for (int J=0;J<409;++J)
    {
        const double Y=N.Next()*366.-183.;
        const double Z=74.+N.Next()*186.;
        if (Z<216. && (std::abs(Y)<54. || std::abs(Y)>70.)) continue;
        Pen{M,{-.036,Y,Z}}.Line(.08+.73*N.Next(),J%4 ? Peel:Paper,
            {{0.,0.},{.79+N.Next(),-.39},{2.34+2.19*N.Next(),-.31}});
    }
    Stroke(M,{-19.,0.,263.},50.,380.,12.,Slate);
    for (int J=0;J<5;++J)
        Stroke(M,{-4.7-9.72*J,0.,256.},9.51,378.,2.1,J%2 ? Cedar:Heart);
    Stroke(M,{-46.,0.,261.},4.,380.,14.,Green);
    Stroke(M,{-47.86,0.,268.},2.76,380.,3.06,Zinc);
    RoomDoor(M);
    Yaw(M,Start,{-205.,0.,0.},180.);
}
// За открытыми торцами галереи видны служебный двор прачечной и два
// жилых крыла. Дальний план не перекрывает камеры перед ограждением.
// Обрезки сайдинга и стёкла — отдельные поверхности на объёмной коробке.
inline void Board(Mesh& M,double X,double Y,double Z,double W,double H,Finish F)
{
    const auto K=Mesh::Index(M.Vertices.size());
    for (double A:{-.5,.5}) for (double B:{-.5,.5})
        M.Add({X,Y+A*W,Z+B*H},{-1.,0.,0.},F);
    M.Indices.insert(M.Indices.end(),{K,K+2,K+1,K+1,K+2,K+3});
}

inline void Sash(Mesh& M,double Y,double Z,Noise& N)
{
    // Разная глубина створок и подоконника, срезы реек ловят свет.
    Stroke(M,{-3.,Y,Z},8.,114.,142.,Pitch);
    Board(M,-7.3,Y,Z,111.,140.,Porcelain);
    for (double S:{-1.,1.})
    {
        const double U=Y+S*25.6;
        const bool Closed=N.Next()>.76;
        Board(M,-7.65,U,Z,46.,130.,Closed ? Peel:Shade);
        for (int J=0;J<4;++J)
        {
            const int D=int(10.*N.Next());
            const unsigned Pane=Closed ? 0x736c58:0x172833;
            Board(M,-7.68,U+(J-1.5)*11.36,Z,11.18,128.,{Pane+unsigned(0x10101*D),.25f,.018f});
        }
        if (!Closed) Board(M,-7.72,U,Z+47.,46.,35.,Mist);
        Board(M,-7.81,U,Z+26.,49.,5.61,Porcelain);
        Board(M,-10.38,Y+S*53.,Z,8.15,142.,Chalk);
    }
    Stroke(M,{-9.1,Y,Z-72.},11.,121.,4.76,Zinc);
    Stroke(M,{-6.68,Y,Z+71.},8.2,124.,7.52,Porcelain);
    Board(M,-10.21,Y,Z,5.1,137.,Chalk);
}

inline void Wing(Mesh& M,double S)
{
    const auto Start=M.Vertices.size();
    Noise N{S>0. ? 453u:873u};
    const Finish Wood=S>0. ? Finish{0x6f4a36,.83f,.012f}:Finish{0x535d4c,.81f,.016f};
    Stroke(M,{55.,0.,44.},110.,1900.,752.,Chalk);
    // Крашеная вагонка под снеговой кромкой, усадочные швы и отливы.
    for (int I=0;I<53;++I)
    {
        const unsigned Stain=unsigned(N.Next()*12.)*0x010101;
        const double Z=-291.+13.47*I;
        Board(M,-1.5,0.,Z,1900.,13.55,Grain);
        Board(M,-1.72,0.,Z,1900.,12.6,{Wood.RGB+Stain,.83f,.015f});
    }
    for (int J=-3;J<=3;++J)
    {
        const double U=270.*J;
        for (double H:{-126.,148.}) Sash(M,U,H,N);
        if (J%2)
        {
            Tube(M,Zinc,5.3,10,14.,{{-12.,U+94.,-312.},{-12.,U+94.,375.},{-31.,U+94.,416.}});
            for (int K=0;K<5;++K)
                Stroke(M,{-10.,U+94.,K*132.-236.},15.3,16.,6.,Slate);
        }
        if (J%3!=0)
        {
            // Ряд вентиляционных решёток чердака с затенёнными жалюзи.
            Stroke(M,{-4.,U,333.},8.3,67.,54.,Chalk);
            Board(M,-8.32,U,333.,59.,46.,Pitch);
            for (int K=-3;K<=3;++K) Board(M,-8.62,U,333.+6.2*K,58.,2.74,Zinc);
        }
    }
    for (double Z:{18.,271.,398.}) Stroke(M,{-5.,0.,Z},11.21,1900.,11.57,Dull);
    Stroke(M,{-14.,0.,409.},40.,1900.,12.,Heart);
    Stroke(M,{-27.,0.,418.},25.,1900.,9.,Zinc);
    for (int J=0;J<18;++J) Stroke(M,{-14.,106.*J-900.,396.},28.,9.,15.,Streak);
    // Скользящий скат крыши. Наружный желоб продолжается до обеих труб.
    const auto Roof=M.Vertices.size();
    Stroke(M,{47.,0.,425.},170.,1900.,9.,Slate);
    for (auto J=Roof;J<M.Vertices.size();++J)
    {
        auto& V=M.Vertices[J];
        V.Position[2]+=.48f*(V.Position[0]+38.f);
        const auto NX=V.Normal[0]-.48f*V.Normal[2];
        const auto Ny=V.Normal[1],Nz=V.Normal[2];
        const auto Norm=Unit({NX,Ny,Nz});
        V.Normal[0]=float(Norm.X);V.Normal[1]=float(Norm.Y);V.Normal[2]=float(Norm.Z);
    }
    Yaw(M,Start,{742.,S*(S>0. ? 825.:914.),0.},90.*S);
}

inline void Courtyard(Mesh& M)
{
    // Продолжение фасада по сторонам от номера и верх стены над карнизом.
    const auto Start=M.Vertices.size();
    Stroke(M,{7.,0.,382.},14.,1960.,224.,Chalk);
    Stroke(M,{7.,0.,-176.},14.,1960.,320.,Slate);
    Noise N{74u};
    for (double S:{-1.,1.})
    {
        Stroke(M,{7.,S*585.,127.},14.,790.,286.,Chalk);
        Stroke(M,{-1.,S*585.,30.},3.,790.,96.,Green);
        Stroke(M,{-2.,S*585.,72.},6.,790.,6.,Slate);
        Stroke(M,{-7.,S*585.,2.},14.21,790.,7.,Zinc);
        for (int I=0;I<3;++I)
        {
            const double Y=S*(327.+232.*I);
            Sash(M,Y,146.,N);
            Sash(M,Y,377.,N);
        }
    }
    for (double H:{273.,480.}) Stroke(M,{-19.,0.,H},51.,1960.,8.,Green);
    Stroke(M,{-1.,0.,289.},4.5,1960.,5.,Peel);
    Yaw(M,Start,{-205.,0.,0.},180.);
    for (double S:{-1.,1.}) Wing(M,S);
    // Плита двора на этаж ниже, узкая отмостка по периметру.
    Stroke(M,{750.,0.,-322.},1910.,1880.,20.,Trim);
    for (double S:{-1.,1.})
    {
        for (int J=0;J<13;++J)
            Stroke(M,{-146.+116.*J,717.*S,-309.},115.,129.,6.,J%3 ? Zinc:Steel);
    }
}

}

inline Mesh Balcony()
{
    Mesh M;
    Gallery::Terrace(M);
    Gallery::Facade(M);
    Gallery::Courtyard(M);
    const auto Start=M.Vertices.size();
    Gallery::Railing(M,183.,true);
    Gallery::Yaw(M,Start,{132.,0.,0.},0.);
    for (double S:{-1.,1.})
    {
        const auto Side=M.Vertices.size();
        Gallery::Railing(M,155.,false);
        Gallery::Yaw(M,Side,{-35.,S*183.,0.},90.*S);
    }
    return M;
}
}
