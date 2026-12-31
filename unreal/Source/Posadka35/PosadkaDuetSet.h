// №41 «Без авторских». Камерный зал и фойе ДК.
// Сцену строим к зрителю −X, затем разворачиваем на 180° вместе с текстом.
// В UE зрители сидят на +X, отсчёт высоты идёт от пола под ногами дуэта.
#pragma once
#include "PosadkaDawnParcel.h"

namespace PosadkaDuet::Set
{
using PosadkaStory::Handset::Mesh;
namespace Detail
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Point;
using PosadkaDawn::Parcel::Bench::Print;
constexpr Finish Velvet{0x550607,.86f,.001f},Bordeaux{0x270204,.93f,.002f},
    Coral{0xb6150d,.43f,.07f},Clay{0x6b2419,.75f,.01f},
    Cream{0xefdfba,.52f,.014f},Gold{0xcf8132,.39f,.45f},Bronze{0x573317,.51f,.41f},
    Dust{0x867253,.88f,.006f},Mint{0x195252,.42f,.037f},Linoleum{0x585444,.51f,.01f},
    Blue{0x071827,.58f,.014f},Glare{0xa1ecff,.24f,.04f},Honey{0xffba4a,.18f,.04f},
    Slate{0x14171b,.58f,.19f},MeshCloth{0x0a0d0e,.88f,.01f};
inline Finish Shade(Finish F,double T)
{
    const auto C=[&](int N){return unsigned(std::clamp(((F.RGB>>N)&255u)*T,0.,255.))<<N;};
    return {C(16)|C(8)|C(0),F.Rough,F.Metal};
}

template<class Shape,class Dye>
inline void Drapery(Mesh& M,int Width,int Height,Shape At,Dye Colour)
{
    const auto Start=Mesh::Index(M.Vertices.size());
    for (int J=0;J<=Height;++J) for (int I=0;I<=Width;++I)
    {
        const double U=double(I)/Width,V=double(J)/Height;
        const auto H=Minus(At(U+.0001,V),At(U-.0001,V));
        const auto A=Minus(At(U,V+.0001),At(U,V-.0001));
        M.Add(At(U,V),Unit(Cross(A,H)),Colour(U,V));
        if (!I || !J) continue;
        const auto B=Start+J*(Width+1)+I,C=B-Width-1;
        M.Indices.insert(M.Indices.end(),{C-1,C,B,B,B-1,C-1});
    }
}

inline void Theatre(Mesh& M)
{
    // Изменяющийся шаг тяжёлых складок, второй план у центрального шва,
    // слегка собранный низ. У каждой половины собственная фаза и плотность.
    for (double D:{-1.,1.})
    {
        const auto Ripple=[&](double U,double V)
        {
            const double A=U*Pi*(23.+D)+.81*std::sin(U*22.)+.52*std::cos(V*4.+D*U*8.);
            return .71*std::cos(A)+.24*std::sin(2.*A+.42)+.15*std::sin(A*.42+V*9.);
        };
        Drapery(M,171,23,[&](double U,double V)
        {
            const double F=Ripple(U,V);
            const double Y=(U-.5)*414.+D*205.;
            return Point{257.+D*3.4+(11.61+6.2*(1.-V))*F,Y,2.+V*470.+1.75*F};
        },[&](double U,double V)
        {
            const double Seam=U<.007 || U>.993 ? .43:1.;
            const double K=.86-.29*Ripple(U,V)+.105*std::sin(43.*U+4.*V)+.13*std::cos(15.*V+4.*U);
            return Shade(Velvet,Seam*K);
        });
        // Кулисы стянуты на высоте 142 см. У ног ткань снова раскрывается.
        const auto Gather=[&](double U,double V)
        {
            const double T=V-.312,F=std::exp(-38.*T*T);
            const double U1=(U-.5)*D+.5;
            const double A=U*13.*Pi+.9*std::sin(T*8.+U*7.);
            const double Y=D*(296.+U1*191.+F*104.*(1.-U1));
            return Point{138.+U1*21.+(11.2-4.6*F)*std::sin(A),Y,1.1+455.*V+.94*std::sin(A)};
        };
        Drapery(M,97,29,Gather,[&](double U,double V)
        {
            const bool Trimmed=D<0. ? U>.967:U<.033;
            return Shade(Trimmed ? Bronze:Bordeaux,.96+.35*std::sin(41.*U-1.+6.*V));
        });
        for (int K=0;K<4;++K)
            Tube(M,K%2 ? Gold:Brass,1.85,8,14.,{{145.,D*399.,151.+3.*K},{120.,D*414.,136.+3.*K},
                {121.,D*462.,133.+3.*K},{147.,D*491.,150.+3.*K}});
        Tube(M,Gold,1.44,9,13.,{{126.,D*416.,141.},{103.,D*387.,119.},{111.,D*380.,103.}});
        M.Part({111.,D*380.,103.},Axis::Bottom,0.,0.,7,{{0.,3.,-68.,Gold},{4.,5.,11.,Brass},
            {7.,3.3,45.,Gold},{22.,6.8,-14.,Bronze},{23.,6.81,61.,Dull}});
        for (int I=-3;I<=3;++I)
            Tube(M,Gold,.49,5,0.,{{107.,D*380.+I,96.},{104.,D*380.+1.7*I,78.+std::sin(I*2.)}});
    }
    for (int I=-2;I<=2;++I)
    {
        // Провисающие фестоны с золотой окантовкой и тканым кантом.
        const auto Swag=[&](double U,double V)
        {
            const double Fold=9.*std::cos(31.*U+V*1.4);
            return Point{119.+8.*(I%2)+Fold,191.*I+208.*(U-.5),
                391.+V*88.-54.*(1.-V)*std::sin(Pi*U)+Fold*.24};
        };
        Drapery(M,46,8,Swag,[&](double U,double V)
        {return Shade(V<.04 ? Gold:Velvet,.98-.31*std::cos(31.*U+V*1.4));});
    }
}

inline void Sign(Mesh& M)
{
    for (double S:{-1.,1.})
    {
        Tube(M,Wire,.42,7,0.,{{218.,S*78.,436.},{218.,S*78.,209.}});
        for (double H:{217.,275.}) Disk(M,{221.,S*78.,H},3.9,3.,Trim,3);
    }
    // Две независимые планки с фигурной фрезеровкой и тёмной тенью букв.
    Shell(M,{223.,0.,274.},Axis::Face,249.,71.,8.5,6.,Brass,4,1.1);
    Plaque(M,{214.5,0.,274.},245.,67.,1.29,4.56,Blue);
    Shell(M,{223.,0.,218.},Axis::Face,282.,39.,8.5,4.,Bronze,4,1.04);
    Plaque(M,{214.5,0.,218.},278.,35.,1.29,2.73,Bordeaux);
    for (int J=0;J<3;++J)
    {
        const double X=213.06-J*.76;
        const auto F=J==2 ? Cream:J==1 ? Gold:Wire;
        Print(M,{X,0.,217.+J*.57},U"ХАРОВСК",24.,F,false);
        Print(M,{X,-24.,272.6+J*.81},U"БПА",48.,F,false);
        Print(M,{X,68.8,272.6+J*.81},U"Н",48.,J==2 ? Coral:F,false);
    }
    for (double S:{-1.,1.})
    {
        for (int I=0;I<6;++I) Disk(M,{213.32,S*110.,249.+10.*I},1.31,1.39,I==2 && S<0. ? Dull:Honey,3);
        Pen{M,{212.78,125.*S,218.}}.Star(7.46,Gold);
    }
}

inline void Boards(Mesh& M)
{
    // Шпунтованный настил, стыки планок разбегаются, на оси сцены
    // лак отполирован подошвами. Линия передней кромки на X=135 в UE.
    Noise G{41};
    for (int I=0;I<34;++I)
    {
        constexpr int N=43;
        const double X=-135.+I*15.,Tint=.68+.38*G.Next();
        const auto K=Mesh::Index(M.Vertices.size());
        for (int J=0;J<=N;++J) for (int S=0;S<5;++S)
        {
            const double U=S==0 ? 0.:S==4 ? 15.:1.+6.5*(S-1);
            const double Y=-600.+1200.*J/N;
            const double Wear=std::exp(-.000018*Y*Y);
            const double Fibre=.84+.17*std::sin(U*.62+Y*.021)+.16*G.Next();
            const double Joint=(J+I*9)%17==0 ? .72:1.;
            const auto F=Finish{0x4c2514,float(.61-.31*Wear+.11*G.Next()),.021f};
            M.Add({X+U,Y,0.},Unit({.024*std::sin(U),.01*(G.Next()-.5),1.}),
                Shade(F,Joint*Tint*Fibre*(S==0 || S==4 ? .38:1.)));
            if (!J || !S) continue;
            const auto A=K+J*5+S;
            M.Indices.insert(M.Indices.end(),{A-6,A,A-5,A-6,A-1,A});
        }
    }
    Stroke(M,{120.,0.,-39.06},510.,1200.,78.,Grain);
    for (double H:{-72.,-16.,-2.41}) Stroke(M,{-135.,0.,H},2.,1198.,3.81,H>-5. ? Brass:Ash);
    for (int I=-26;I<=26;++I)
        Stroke(M,{-135.,22.*I,-41.7},2.1,11.,43.,Elm);
}

inline void Box(Mesh& M,bool Lobby)
{
    const double Front=Lobby ? -690.:-1200.,Rear=Lobby ? 206.:375.,Width=Lobby ? 370.:600.;
    const double Length=Rear-Front,X=.5*(Rear+Front),Bottom=Lobby ? 0.:-78.,Top=Lobby ? 325.:537.;
    const double Z=.5*(Top+Bottom);
    Stroke(M,{X,0.,Top+4.},Length,2.*Width,8.,Plaster);
    for (double Side:{1.,-1.})
    {
        const double Y=Side*(Width+4.);
        Stroke(M,{X,Y,Z},Length,8.,Top-Bottom,Silk);
        Stroke(M,{Side>0. ? Rear+4.:Front-4.,0.,Z},8.,Width*2.+16.,Top-Bottom,Lobby ? Plaster:Bordeaux);
        for (double H:{Bottom+6.,Bottom+97.,Top-18.})
            Stroke(M,{X,Y-Side*6.,H},Length,4.,8.,Elm);
        for (int I=0;I<13;++I)
        {
            const double U=Front+(I+.5)*Length/13.;
            Stroke(M,{U,Y-Side*5.,Bottom+51.},Length/13.-2.,2.,82.,I%3==0 ? Grain:Ash);
            Stroke(M,{U,Y-Side*9.,Z+46.},5.,10.,Top-Bottom-141.,Brass);
        }
        for (int I=0;I<4;++I)
        {
            const auto A=M.Vertices.size();
            Plaque(M,{0.,0.,0.},18.,45.,12.,5.,Brass);
            Plaque(M,{-12.,0.,0.},12.,38.,6.,4.,Light);
            Yaw(M,A,{Front+(.12+.265*I)*Length,Y-Side*4.,Bottom+182.},Side*90.);
        }
    }
    for (int I=1;I<=7;++I)
        Stroke(M,{Front+Length*I/8.,0.,Top-7.},24.,Width*2.,14.,Lobby ? Paper:Elm);
}

inline void Exit(Mesh& M,bool Lobby)
{
    const auto A=M.Vertices.size();
    const double X=Lobby ? -690.:-1200.;
    const double Z=Lobby ? 0.:-78.;
    // Парадная дверь с фрамугой. Светлые стёртые нажимные планки.
    Shell(M,{0.,0.,127.},Axis::Face,206.,254.,6.,4.,Elm);
    for (double S:{-1.,1.})
    {
        const double Y=47.*S;
        Plaque(M,{-6.,Y,106.},92.,211.,3.,2.7,Ash);
        Plaque(M,{-9.,Y,147.},72.,104.,3.,3.,Grain);
        Plaque(M,{-12.,Y,147.},68.,100.,1.,2.,Glass);
        Plaque(M,{-9.,Y,46.},72.,79.,2.,3.,Grain);
        for (int I=-3;I<=3;++I) Stroke(M,{-13.4,Y+I*9.,147.},1.17,.95,100.,Trim);
        for (double H:{108.,147.,188.}) Stroke(M,{-13.5,Y,H},1.24,70.,1.47,Brass);
        Stroke(M,{-11.,Y,14.},3.,88.,14.,Bronze);
        Tube(M,Brass,1.42,8,7.,{{-9.,12.*S,90.},{-19.,12.*S,90.},{-19.,12.*S,133.},{-9.,12.*S,133.}});
    }
    Plaque(M,{-6.,0.,232.},92.,26.,6.,2.,Bottle);
    Print(M,{-12.2,0.,232.},U"ВЫХОД",13.,Light,false);
    Yaw(M,A,{X,0.,Z},180.);
}

inline void Audience(Mesh& M)
{
    Stroke(M,{-667.5,0.,-82.},1065.,1200.,8.,Grain);
    for (double D:{-1.,1.})
    {
        for (double Y:{58.,478.}) Stroke(M,{-675.,D*Y,-77.7},1030.,2.,.5,Brass);
        for (int J=0;J<8;++J)
        {
            const double X=-352.-J*104.;
            Stroke(M,{X+8.,D*271.,-45.},7.,387.,7.,FramePaint);
            for (int I=0;I<7;++I)
            {
                const double Y=D*(103.+56.*I);
                const auto Mat=Shade(Velvet,.68+.22*std::sin(J*3.14+I*1.2));
                Plaque(M,{X-5.,Y,-17.},50.,59.,10.,6.,Mat,2,Axis::Back);
                Plaque(M,{X+26.,Y,-42.},49.,41.,11.,4.,Mat,2,Axis::Top);
                Stroke(M,{X+8.,Y,-62.},6.,6.,32.,Wire);
                Stroke(M,{X+8.,Y+D*27.,-31.},5.,4.,30.,Trim);
                Stroke(M,{X+19.,Y+D*27.,-14.},41.,5.,4.,Ash);
            }
        }
        for (int I=0;I<4;++I)
        {
            const double Top=-15.6*(I+1);
            Stroke(M,{-150.-I*30.,D*353.,.5*(Top-78.)},30.,143.,Top+78.,Elm);
            Stroke(M,{-163.-I*30.,D*353.,Top+.11},3.8,141.,.21,Brass);
        }
        for (double Y:{277.,429.})
        {
            Tube(M,Brass,2.48,9,12.,{{-264.,D*Y,-78.},{-264.,D*Y,15.},
                                      {-121.,D*Y,91.},{-58.,D*Y,91.},{-58.,D*Y,0.}});
            Tube(M,Dull,1.34,7,0.,{{-162.,D*Y,-15.6},{-162.,D*Y,69.}});
        }
        // Шаговые огни в начале центрального прохода.
        for (int I=0;I<6;++I) Stroke(M,{-284.-145.*I,D*56.,-77.63},19.,5.,.64,Honey);
    }
}

inline void Sound(Mesh& M,double S)
{
    const auto A=M.Vertices.size();
    // Пассивный сателлит над сабвуфером, проушины, кольца подвесов,
    // утопленные порты, скобы, решётка и защищённые алюминием углы.
    for (int I=0;I<2;++I)
    {
        const double H=I ? 99.:33.,R=I ? 16.:24.,Y=I ? 45.:62.,X=I ? -23.:-29.;
        Shell(M,{-X,0.,H},Axis::Face,Y,65.,-2.*X,2.,MeshCloth,3,.77);
        Plaque(M,{X,0.,H},Y-4.,61.,1.,1.6,Foam);
        for (double D:{1.,-1.})
        {
            for (double E:{1.,-1.})
                Plaque(M,{X+.3,D*(Y*.5-3.),H+28.9*E},6.,6.,2.,1.,Trim);
            if (I) Plaque(M,{X-1.,D*8.,H+22.},13.,8.,2.,2.,Wire);
            else Disk(M,{X-1.,D*16.,H-25.},3.,1.3,Panel,4);
        }
        M.Part({X-1.,0.,H+(I ? -7.:3.)},Axis::Face,0.,0.,8,
            {{0.,R,-77.,Wire},{1.86,R-.74,15.,Wire},{2.27,R-2.1,61.,Trim},{1.48,R-3.,89.,Ebony},
             {.75,R*.3,89.,Panel},{2.1,R*.17,69.,MeshCloth}});
        for (int L=-9;L<=9;++L)
        {
            const double T=L*.097;
            Stroke(M,{X-3.6,R*T,H+(I ? -7.:3.)},.6,.36,2.*R*std::sqrt(1.-T*T),Wire);
        }
        Plaque(M,{X-3.,0.,H-28.},9.,3.8,.4,.46,Nickel);
        Print(M,{X-3.49,0.,H-28.},U"35",2.65,Ink,false);
    }
    Tube(M,Wire,.8,8,14.,{{23.,0.,96.},{40.,5.,79.},{41.,-20.,.91},{88.,-15.,.89},{155.,22.,.87}});
    Yaw(M,A,{-44.,S*241.,0.},S*12.);
}

inline void Rig(Mesh& M)
{
    for (double X:{-107.,136.})
    {
        const bool Rear=X>0.;
        const double Z=Rear ? 274.:341.,Y=Rear ? 247.:175.;
        Tube(M,Steel,3.6,10,0.,{{X,-487.,Z+38.},{X,487.,Z+38.}});
        for (double D:{-1.,1.})
        {
            Tube(M,Wire,1.4,8,0.,{{X,D*(Y+44.),Z+38.},{X,D*(Y+44.),534.}});
            Tube(M,Trim,1.73,8,5.,{{X,D*Y-17.,Z+5.},{X,D*Y-17.,Z+38.},
                                   {X,D*Y+17.,Z+38.},{X,D*Y+17.,Z+5.}});
            M.Part({X,D*Y,Z+25.},Axis::Bottom,0.,0.,6,
                {{0.,9.,-90.,Wire},{2.,12.,-33.,Trim},{22.,12.,0.,Wire},{25.,14.,-45.,Wire},
                 {28.,14.,28.,Steel},{28.,11.,90.,Trim},{29.,9.,74.,Rear ? Honey:Glare}});
            for (double T:{-1.,1.})
                Stroke(M,{X,D*Y+T*14.,Z-6.},23.,1.4,7.,Wire);
        }
    }
}

inline void Till(Mesh& M)
{
    // Закрытая касса, опущенная штора, гнутые латунные прутья.
    Shell(M,{206.,0.,123.},Axis::Face,176.,237.,10.,7.,Ash,4,.93);
    Shell(M,{196.,0.,155.},Axis::Face,152.,132.,4.,6.,Brass,4,.83);
    Plaque(M,{192.,0.,155.},145.,125.,1.,4.,Blue);
    for (int I=-15;I<=15;++I)
    {
        const double Y=I*4.54;
        M.Part({191.,Y,96.},Axis::Top,0.,0.,4,{{0.,2.28,-34.,Bordeaux},
            {50.,2.17,0.,Maroon},{88.,2.14,0.,Bordeaux},{119.,2.29,34.,Velvet}});
    }
    for (int I=-6;I<=6;++I)
    {
        const double Y=I*10.65;
        Tube(M,Brass,.82,8,4.,{{188.,Y,96.},{185.45,Y,108.},{188.,Y,127.},{188.,Y,216.}});
        for (double Z:{128.,181.}) Disk(M,{188.,Y,Z},2.18,2.81,Gold,3);
    }
    for (double H:{128.,181.}) Stroke(M,{188.61,0.,H},2.,144.,2.,Bronze);
    for (double S:{-1.,1.})
    {
        Stroke(M,{188.,S*74.,157.},7.,3.54,127.,Elm);
        Tube(M,Wire,.27,6,0.,{{184.,S*32.,215.},{182.,S*19.,169.}});
        Plaque(M,{196.,S*35.,52.},64.,78.,3.,3.,Grain);
        Plaque(M,{193.,S*35.,52.},56.,70.,1.5,2.,Ash);
        for (int I=0;I<6;++I) Stroke(M,{191.,S*(13.+8.*I),52.},1.,3.,63.,Elm);
    }
    Shell(M,{183.,0.,158.},Axis::Face,78.,22.,1.7,1.,Gilt);
    Plaque(M,{181.3,0.,158.},75.,19.,.74,.79,Maroon);
    Print(M,{180.31,0.,158.},U"ЗАКРЫТО",9.7,Cream,false);
    Plaque(M,{196.,0.,230.},123.,19.,4.,3.,Bottle);
    Print(M,{191.8,0.,230.},U"КАССА",14.,Light,false);
    Shell(M,{181.,0.,93.},Axis::Top,174.,49.,6.,3.1,Elm,4,1.3);
    Stroke(M,{156.1,0.,96.},1.,167.,1.66,Brass);
    for (int I=0;I<9;++I)
    {
        const auto A=M.Vertices.size();
        Stroke(M,{0.,0.,0.},19.,13.,.184,I%2 ? Paper:Sheet);
        Pen{M,{0.,0.,.117},true}.Star(5.,Clay);
        Yaw(M,A,{168.,44.,99.1+I*.19},11.*std::sin(I*1.3));
    }
    // Излучатель переговорного устройства.
    Disk(M,{190.,-78.,137.},10.,8.,Brass,7);
    Disk(M,{182.,-78.,137.},8.47,1.35,Wire,7);
    for (int I=-5;I<=5;++I) Stroke(M,{180.3,-78.,137.+1.41*I},.73,
        2.*std::sqrt(69.-2.*I*I),.76,Nickel);
    Tube(M,Wire,.58,8,4.,{{185.,-78.,128.},{182.,-82.,111.},{191.,-82.,99.}});
}

inline void Poster(Mesh& M,double S)
{
    const double Y=S*230.;
    Shell(M,{206.,Y,158.},Axis::Face,127.,173.,7.,3.,Grain,4,.86);
    Plaque(M,{199.,Y,158.},121.,167.,2.,1.,Gold);
    Plaque(M,{197.,Y,158.},116.,162.,1.,1.,S>0. ? Blue:Mint);
    for (int I=0;I<36;++I)
    {
        const double U=I*3.-52.5;
        const double Z=12.+12.*std::sin(.43*I+2.*S)+5.*std::cos(.87*I);
        Stroke(M,{195.71,Y+U,125.+Z*.5},.41,2.1,12.+Z,S>0. ? Jade:Bottle);
    }
    Print(M,{195.78,Y,220.},U"ХАРОВСК",10.,Paper,false);
    Print(M,{195.7,Y,195.},S>0. ? U"БПАН":U"ЗВУК",20.,Cream,false,1);
    Print(M,{195.7,Y,103.},U"18 00",12.,Gold,false);
    // Винил и игла с контргрузом на афише.
    Disk(M,{195.,Y,154.},24.,1.,Ink,10);
    Disk(M,{194.,Y,154.},21.,.23,Trim,10);
    Disk(M,{193.77,Y,154.},20.,.36,Wire,10);
    Disk(M,{193.41,Y,154.},9.,.4,Coral,9);
    Pen{M,{192.96,Y,154.}}.Star(6.,Cream);
    Tube(M,Nickel,.8,9,4.,{{193.,Y+35.,174.},{192.,Y+29.,152.},{192.,Y+16.,144.}});
    Disk(M,{194.,Y+35.,174.},4.,2.,Brass,6);
    for (double D:{-1.,1.})
        for (double H:{90.,226.}) Disk(M,{196.,Y+52.*D,H},1.34,1.,Brass,4);
}

inline void Lobby(Mesh& M)
{
    Stroke(M,{-242.,0.,-2.1},896.,740.,4.,Slate);
    Noise G{412};
    for (int I=0;I<21;++I) for (int J=0;J<18;++J)
    {
        const double DX=896./21.,DY=740./18.;
        const auto F=(J==2 || J==15 || I==2 || I==18) ? Grain:(I+J)%2==0 ? Linoleum:Dust;
        Stroke(M,{-690.+(I+.5)*DX,-370.+(J+.5)*DY,-.05},DX-.22,DY-.22,.1,Shade(F,.82+.19*G.Next()));
    }
    // Дубовая обшивка, тонкие вертикальные швы, разнобой шпона.
    for (int I=-23;I<=23;++I)
        Stroke(M,{205.,I*15.46,47.},2.,15.18,94.,Shade(Elm,.61+.72*G.Next()));
    for (double S:{-1.,1.})
    {
        Stroke(M,{203.,230.*S,98.},6.,277.,7.,Brass);
        Stroke(M,{203.,230.*S,7.},6.,277.,12.,Grain);
        Poster(M,S);
        // Плафон из тёплого стекла и латунное бра.
        const double Y=145.*S;
        Disk(M,{206.,Y,184.},13.,5.,Brass,6);
        Tube(M,Brass,2.,10,9.,{{202.,Y,184.},{162.,Y,174.},{162.,Y,189.}});
        M.Part({162.,Y,184.},Axis::Top,0.,0.,8,{{0.,4.,-90.,Bronze},{4.,9.,-37.,Brass},
            {8.,11.7,-21.,Paper},{23.,11.4,9.,Light},{25.,12.3,-24.,Gold},{28.,11.,73.,Brass}});
        M.Part({-20.,108.*S,325.},Axis::Bottom,0.,0.,8,{{0.,9.,-53.,Brass},{5.,2.,38.,Bronze},
            {29.,2.,0.,Brass},{34.,24.,-44.,Pine},{40.,29.,-9.,Gold},{46.,27.,42.,Porcelain},{51.,18.,74.,Light}});
        // Скамьи у стен, сварные гнутые опоры.
        for (int J=-2;J<=2;++J)
        {
            const double X=-272.+J*159.;
            for (double D:{-1.,1.})
                Tube(M,Trim,2.,8,8.,{{X+57.*D,S*293.,1.},{X+57.*D,S*293.,41.},
                                     {X+57.*D,S*339.,41.},{X+57.*D,S*339.,1.}});
            for (int K=0;K<5;++K)
                Plaque(M,{X,S*(295.+K*10.),43.},9.,151.,4.,2.,K%2 ? Grain:Ash,2,Axis::Top);
        }
    }
    Till(M);
}
}

inline Mesh Stage(bool Private)
{
    Mesh M;
    Detail::Box(M,Private);
    Detail::Exit(M,Private);
    if (Private) Detail::Lobby(M);
    else
    {
        Detail::Boards(M);
        Detail::Theatre(M);
        Detail::Sign(M);
        Detail::Audience(M);
        for (double Side:{-1.,1.}) Detail::Sound(M,Side);
        Detail::Rig(M);
    }
    for (auto& V:M.Vertices) for (auto* P:{V.Position,V.Normal})
    {
        P[0]=-P[0];
        P[1]=-P[1];
    }
    return M;
}
}
