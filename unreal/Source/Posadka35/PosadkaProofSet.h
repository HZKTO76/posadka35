// №40 «Эксперт на час». Интерьер ночного зала на Харовской.
// Сантиметры UE. Свободный стол под кассеты и бумаги находится у X=13.
#pragma once
#include "PosadkaDawnParcel.h"

namespace PosadkaProof::Set
{
using PosadkaStory::Handset::Mesh;
namespace Detail
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaDawn::Parcel::Bench::Print;
constexpr Finish Green{0x0d3530,.47f,.06f},Sea{0x316668,.51f,.03f},Navy{0x06142c,.42f,.05f},
    Evening{0x050d16,.17f,.19f},Cinder{0x25282b,.83f,.035f},Cornice{0x837756,.77f,.012f},
    Tile{0x4f473a,.52f,.014f},Red{0x820a09,.39f,.046f},Tea{0x99501d,.53f,.019f},
    Mint{0x80a797,.54f,.02f},Gold{0xff9524,.36f,.06f},Cool{0xd5f4ff,.23f,.062f},
    Snow{0xdcd0ad,.82f,.01f},Pearl{0x878784,.28f,.68f};
inline Finish Shade(Finish F,double K)
{
    const auto C=[&](int S) {return unsigned(std::clamp(((F.RGB>>S)&255u)*K,0.,255.))<<S;};
    return {C(16)|C(8)|C(0),F.Rough,F.Metal};
}

inline void Table(Mesh& M)
{
    Stroke(M,{13.,0.,97.34},72.,164.,5.28,Elm);
    // Слои тёмного шпона и лак с матовой полосой под локтями.
    Noise G{3539u};
    const auto K=Mesh::Index(M.Vertices.size());
    constexpr int N=64,W=116;
    for (int I=0;I<=N;++I) for (int J=0;J<=W;++J)
    {
        const double X=-23.+I*72./N,Y=-82.+J*164./W;
        const double Knot=std::hypot(X-21.,.38*(Y+26.));
        const double D=X+.36*std::sin(.08*Y)+.63*std::exp(-.007*Knot*Knot);
        const double Fibre=.106*std::sin(3.1*D)+.13*std::cos(.86*D+.017*Y)+.081*std::cos(Knot);
        const double Wear=std::exp(-.0042*(X+11.)*(X+11.));
        const auto Wood=Finish{0x643717,float(.33+.19*Wear+.15*G.Next()),.02f};
        const double Tone=(.74+Fibre+.21*G.Next())*(1.-.44*std::exp(-Knot*Knot*.21));
        M.Add({X,Y,100.},Unit({.086*Fibre,(G.Next()-.5)*.019,1.}),Shade(Wood,Tone));
        if (!I || !J) continue;
        const auto B=K+I*(W+1)+J,C=B-W-1;
        M.Indices.insert(M.Indices.end(),{C-1,B,B-1,C-1,C,B});
    }
    for (double S:{-1.,1.})
    {
        Stroke(M,{13.+S*35.60,0.,97.7},.79,164.,2.31,Pearl);
        Stroke(M,{13.,S*81.60,97.7},72.,.79,2.31,Pearl);
        Stroke(M,{13.,S*65.,91.},56.,5.,8.,Green);
        Stroke(M,{13.,S*65.,15.},56.,4.9,4.86,Trim);
        for (double D:{-1.,1.})
        {
            const double X=13.+D*27.;
            Shell(M,{X,S*65.,2.},Axis::Top,6.,6.,92.,1.08,Green,3,.43);
            Shell(M,{X,S*65.,0.},Axis::Top,7.,7.,4.5,1.38,Rubber,3,.44);
            Tube(M,Steel,1.31,9,0.,{{X,S*65.,65.},{X,S*42.,93.}});
        }
        Stroke(M,{13.+S*27.,0.,91.},5.,141.,7.,Green);
        for (int J=0;J<12;++J)
        {
            const double Y=S*(68.41+G.Next()*11.);
            Pen{M,{-22.,Y,100.021},true}.Line(.08+G.Next()*.22,Scratch,{{0.,0.},{.27,1.+3.*G.Next()}});
        }
    }
    Tube(M,Nickel,1.53,13,0.,{{16.,-65.,15.},{16.,65.,15.}});
    Plaque(M,{-16.41,0.,91.},39.,6.,.38,.61,Green);
    Print(M,{-16.86,0.,91.},U"ХАРОВСК",3.72,Snow,false);
}

inline void Floor(Mesh& M)
{
    Noise G{0x4040u};
    // Метлахская плитка, швы заподлицо и матовый след прохода.
    for (int I=0;I<24;++I) for (int J=0;J<24;++J)
    {
        const auto K=Mesh::Index(M.Vertices.size());
        const double X=-510.+I*37.,Y=-444.+J*37.;
        auto F=(I==2 || I==21 || J==2 || J==21) ? Green:(I+J)%2 ? Tile:Cinder;
        F.Rough=float(.24+.23*G.Next()+.21*std::exp(-.00009*(X+105.)*(X+105.)));
        const double Tone=.77+G.Next()*.27;
        for (int H=0;H<2;++H)
        {
            const double R=18.5-.46*H;
            for (int D=0;D<4;++D)
            {
                const double A=D==0 || D==3 ? -1.:1.,B=D<2 ? -1.:1.;
                M.Add({X+18.5+A*R,Y+18.5+B*R,0.},Unit({.027*A,.027*B,1.}),
                    H ? Shade(F,Tone+.08*G.Next()):Ink);
            }
        }
        for (int D=0;D<4;++D)
        {
            const auto A=K+D,B=K+(D+1)%4;
            M.Indices.insert(M.Indices.end(),{A,A+4,B,B,A+4,B+4});
        }
        M.Indices.insert(M.Indices.end(),{K+4,K+6,K+5,K+4,K+7,K+6});
    }
}

inline void Clock(Mesh& M)
{
    Shell(M,{378.,0.,243.},Axis::Face,262.,61.,25.,4.41,Pearl,5,1.41);
    Plaque(M,{353.,0.,243.},258.,57.,1.86,3.21,Navy);
    Print(M,{350.96,0.,243.},U"ХАРОВСК",30.,Snow,false);
    Tube(M,Steel,2.81,12,0.,{{377.,0.,170.},{359.,0.,170.}});
    M.Part({361.,0.,170.},Axis::Face,0.,0.,22,{{0.,31.,-71.,Wire},{2.,32.,-9.,Trim},
        {11.,32.,11.,Steel},{12.,31.,35.,Nickel},{13.,29.18,79.,Nickel},{10.,28.,153.,Navy},
        {10.,27.,81.,Porcelain}});
    for (int I=0;I<60;++I)
    {
        const double A=I*Pi/30.,R=I%5 ? 25.61:22.;
        const auto PointAt=[&](double D){return PosadkaStory::Handset::Point{350.61,D*std::sin(A),170.+D*std::cos(A)};};
        Tube(M,Navy,I%5 ? .29:.81,6,0.,{PointAt(R),PointAt(26.81)});
    }
    Tube(M,Wire,1.17,10,0.,{{349.,0.,170.},{349.,-11.,182.}});
    Tube(M,Red,.78,9,0.,{{347.,0.,170.},{347.,22.,166.}});
    Disk(M,{351.,0.,170.},2.21,5.,Brass,7);
}

inline void Lockers(Mesh& M)
{
    Stroke(M,{351.,-265.,104.},54.,222.,208.,Wire);
    Plaque(M,{373.,-265.,239.},202.,35.,12.,1.77,Navy);
    Print(M,{360.,-265.,239.},U"КАМЕРЫ ХРАНЕНИЯ",11.81,Cool,false);
    Noise G{93u};
    for (int I=0;I<5;++I) for (int J=0;J<4;++J)
    {
        const double Y=-265.+44.*(I-2),Z=30.+50.4*J;
        const auto Paint=Shade(I==3 && J==1 ? Maroon:J%2 ? Sea:Green,.81+.28*G.Next());
        Shell(M,{325.,Y,Z},Axis::Face,43.31,49.41,4.,1.21,Paint,2,.69);
        for (int D=0;D<3;++D)
        {
            Stroke(M,{320.91,Y,Z+9.+3.*D},1.21,30.,1.41,Wire);
            Stroke(M,{320.39,Y,Z+9.83+3.*D},1.25,31.,1.37,Paint);
        }
        for (double D:{-1.,1.}) Stroke(M,{320.,Y-20.,Z+D*12.},3.71,2.61,7.,Steel);
        Disk(M,{321.31,Y+15.,Z-6.},3.48,2.14,Nickel,4);
        Stroke(M,{319.,Y+15.,Z-6.},.53,.61,3.61,Wire);
        const int Id=11+I+(3-J)*5;
        const char32_t Label[]{char32_t(U'0'+Id/10),char32_t(U'0'+Id%10),0};
        Plaque(M,{321.11,Y-4.,Z-5.},17.,11.,.72,.91,Paper,2);
        Print(M,{320.22,Y-4.,Z-5.},Label,5.31,Navy,false);
    }
}

// Парные скамьи с чугунными дугами и лакированными планками.
inline void Bench(Mesh& M,double X,double Y,double Angle)
{
    const auto Start=M.Vertices.size();
    for (double D:{-1.,1.})
    {
        const double U=D*69.;
        for (double V:{-1.,1.})
        {
            Tube(M,Steel,2.71,10,0.,{{V*21.,U,2.},{V*15.,U,39.}});
            Stroke(M,{V*21.,U,1.31},13.,8.,2.62,Wire);
        }
        Tube(M,Green,2.81,11,7.,{{-18.,U,23.},{-28.,U,64.},{20.,U,64.},{24.,U,82.}});
        Tube(M,Wire,2.71,10,3.,{{-25.,U,39.},{18.,U,39.},{27.,U,89.}});
    }
    for (int J=0;J<6;++J)
    {
        const double U=-21.61+7.21*J;
        const auto Paint=J%3 ? Ash:Tea;
        Shell(M,{U,0.,41.},Axis::Top,165.,6.92,3.6,.82,Paint,2,.45);
        Shell(M,{21.98+J*1.25,0.,48.+7.53*J},Axis::Face,165.,7.36,4.61,.61,Paint,2,.45);
        for (double D:{-69.,69.})
            Disk(M,{17.61+J*1.25,D,48.+7.53*J},.73,.59,Nickel,2);
    }
    Yaw(M,Start,{X,Y,0.},Angle);
}

inline void Board(Mesh& M)
{
    // Вымышленный ночной график, у корешка схемы отдельная латунная рейка.
    Shell(M,{378.,254.,172.},Axis::Face,211.,158.,14.,3.61,Trim,3,.61);
    Plaque(M,{364.,254.,172.},204.,151.,2.13,1.67,Navy);
    Print(M,{361.72,254.,223.},U"ОТПРАВЛЕНИЕ",13.52,Cool,false);
    for (int I=0;I<4;++I)
    {
        const double H=195.-I*24.;
        const auto Dest=I==0 ? U"ВОЛОГДА":I==1 ? U"МОСКВА":I==2 ? U"ВЕЛЬСК":U"КИРОВ";
        const auto Time=I==0 ? U"22 41":I==1 ? U"23 56":I==2 ? U"01 37":U"03 15";
        Print(M,{361.61,205.,H},Dest,11.,Snow,false);
        Print(M,{361.61,309.,H},Time,11.,Gold,false);
        for (double D:{-1.,1.}) Disk(M,{361.79,309.,H+2.43*D},.79,.35,Gold,3);
        Stroke(M,{361.71,254.,H-11.1},.9,194.,1.,Trim);
    }
    for (double U:{159.,349.}) Tube(M,Steel,1.61,9,0.,{{376.,U,96.},{376.,U,249.}});
}

inline void Back(Mesh& M)
{
    const auto Start=M.Vertices.size();
    for (double D:{-1.,1.})
    {
        const double Y=211.*D;
        Stroke(M,{504.,Y,138.},15.,196.,214.,Green);
        Stroke(M,{491.,Y,156.},16.,162.,113.,Evening);
        for (int I=-7;I<=7;++I)
            Stroke(M,{482.,Y+I*10.,170.},1.95,2.16,86.,Steel);
        Stroke(M,{477.,Y,105.},48.,192.,8.,Elm);
        for (double S:{-1.,1.})
            Tube(M,Wire,1.74,8,0.,{{457.,Y+74.*S,101.},{496.,Y+74.*S,63.}});
        Plaque(M,{493.,Y,239.},137.,37.,3.,1.81,Navy);
        Print(M,{489.81,Y,239.},D<0. ? U"КАССА 1":U"КАССА 2",15.71,Snow,false);
        Plaque(M,{480.,Y,165.},78.,23.,3.,1.,Maroon);
        Print(M,{476.86,Y,165.},U"ЗАКРЫТО",8.47,Porcelain,false);
        Stroke(M,{503.,D*45.,107.},13.,89.,214.,Elm);
        Stroke(M,{493.,D*45.,139.},9.,72.,126.,Evening);
        Stroke(M,{487.,D*45.,64.},9.,82.,5.,Steel);
        Tube(M,Nickel,1.87,10,5.,{{487.,D*17.,89.},{478.,D*17.,89.},{478.,D*17.,131.},{487.,D*17.,131.}});
        Shell(M,{494.,D*45.,33.},Axis::Face,76.,46.,3.,1.61,Trim);
    }
    Plaque(M,{509.,0.,239.},171.,35.,13.,1.71,Green);
    Print(M,{495.83,0.,239.},U"ВЫХОД К ПОЕЗДАМ",10.43,Cool,false);
    Yaw(M,Start,{},180.);
}

inline void Walls(Mesh& M)
{
    Stroke(M,{-66.,0.,350.},888.,888.,10.,Cornice);
    for (double X:{-515.,383.})
    {
        Stroke(M,{X,0.,172.5},10.,888.,345.,Plaster);
        for (double H:{14.,124.,287.,336.}) Stroke(M,{X,0.,H},25.,888.,8.1,Cornice);
    }
    for (int I=-3;I<=2;++I)
    {
        const double X=148.*I+8.;
        Stroke(M,{X,0.,335.},13.,888.,20.,Tile);
        for (double D:{-1.,1.})
        {
            const double Y=D*440.;
            Stroke(M,{X,Y,172.5},148.,8.,345.,Green);
            Stroke(M,{X,Y-D*8.,191.},136.,14.,211.,Elm);
            for (double S:{-1.,1.})
            {
                const double U=X+S*31.;
                Stroke(M,{U,Y-D*14.,191.},55.,8.,197.,Evening);
                Stroke(M,{U,Y-D*20.,231.},56.,8.,6.,Trim);
                Stroke(M,{U+17.,Y-D*19.,191.},2.,2.,188.,Navy);
            }
            Stroke(M,{X,Y-D*19.,86.},126.,48.,7.,Cornice);
            for (int J=-6;J<=6;++J)
                Stroke(M,{X+8.71*J,Y-D*22.,41.},7.43,15.,56.,Pearl);
            for (double H:{18.,64.}) Stroke(M,{X,Y-D*24.,H},117.,9.,7.,Steel);
        }
    }
}


// У скамьи дорожный фибровый чемодан с напрессованными уголками.
// На одном остался ярлык багажного отделения, на другом пара наклеек.
inline void Suitcase(Mesh& M,double X,double Y,double Heading,bool Tag)
{
    const auto Start=M.Vertices.size();
    const auto Paint=Tag ? Grain:Navy;
    Shell(M,{11.,0.,20.},Axis::Face,59.,40.,22.,4.,Paint,6,1.37);
    Shell(M,{2.,0.,20.},Axis::Face,59.92,40.94,1.21,4.22,Dull,4,.43);
    for (double D:{-1.,1.})
    {
        Plaque(M,{-10.91,D*18.,20.},4.,39.,1.21,.71,Vinyl);
        Stroke(M,{0.,D*18.,39.91},21.,4.,.87,Vinyl);
        Plaque(M,{-12.,D*18.,26.},4.31,7.91,.92,.74,Brass);
        Plaque(M,{-12.83,D*18.,26.},3.17,4.48,.31,.42,Elm);
        Stroke(M,{-13.11,D*18.,25.},.44,3.92,.73,Gilt);
        for (double S:{-1.,1.})
        {
            Shell(M,{-8.,D*26.,20.+16.*S},Axis::Face,6.,6.,3.68,1.94,Brass,4,.76);
            Disk(M,{-11.57,D*26.,20.+16.*S},.74,.48,Gilt,3);
        }
        Stroke(M,{1.,D*9.,40.26},6.,5.,1.47,Dull);
    }
    Tube(M,Bakelite,1.27,11,3.,{{1.,-9.,40.},{1.,-9.,46.},{1.,9.,46.},{1.,9.,40.}});
    if (Tag)
    {
        Tube(M,Paper,.24,6,0.,{{1.,-8.,44.},{-13.,-4.,32.}});
        Plaque(M,{-11.71,-4.,26.},9.,13.,1.43,.91,Paper);
        Print(M,{-13.21,-4.,28.},U"35",3.18,Navy,false);
        for (int I=0;I<14;++I) Stroke(M,{-13.28,-7.21+.47*I,23.51},.18,I%2 ? .18:.33,3.51,Wire);
    }
    else
    {
        Disk(M,{-11.,0.,20.},8.91,.62,Paper,8);
        Disk(M,{-11.59,0.,20.},8.43,.48,Red,8);
        Print(M,{-12.21,0.,20.},U"БПАН",3.21,Porcelain,false);
    }
    Yaw(M,Start,{X,Y,.51},Heading);
}

inline void Passenger(Mesh& M)
{
    Suitcase(M,198.,-53.,-13.,true);
    Suitcase(M,-205.,303.,71.,false);
    // У изголовья рядов — пара репродукторов и красная линия пути.
    for (double D:{-1.,1.})
    {
        const double Y=D*96.;
        Tube(M,Trim,1.11,9,7.,{{376.,Y,259.},{369.,Y,252.},{369.,Y,174.},{349.,Y,174.}});
        Shell(M,{369.,Y,174.},Axis::Face,37.,47.,27.,4.54,Ivory,4,1.48);
        Plaque(M,{342.,Y,174.},33.,42.,1.26,3.12,Trim);
        Disk(M,{340.87,Y,172.},13.91,.97,Felt,7);
        for (int I=-7;I<=7;++I)
        {
            const double H=I*2.36;
            Shell(M,{340.,Y,174.+H},Axis::Face,29.91,1.14,1.21,.52,Pearl,2,.33);
        }
        for (double V:{-1.,1.})
            for (double S:{-1.,1.}) Disk(M,{341.,Y+V*14.,174.+S*18.},.84,.39,Nickel,3);
    }
    Plaque(M,{369.,0.,98.},202.,35.,3.1,1.36,Navy);
    Stroke(M,{365.66,0.,101.},.71,186.,1.68,Red);
    for (int I=-2;I<=2;++I)
    {
        const double Y=39.*I;
        Disk(M,{365.31,Y,101.},I ? 2.71:3.37,1.32,I ? Porcelain:Gold,4);
        const char32_t* Name=I==-2 ? U"ВОЛОГДА":I==-1 ? U"СУХОНА":I==0 ? U"ХАРОВСКАЯ":
            I==1 ? U"ПУНДУГА":U"ВЕЛЬСК";
        Print(M,{365.61,Y,90.},Name,4.13,I ? Snow:Gold,false);
    }
}

inline void Lights(Mesh& M)
{
    for (double X:{-319.,-56.,219.}) for (double S:{-1.,1.})
    {
        const double Y=(X==-56. ? 72.:192.)*S;
        for (double D:{-1.,1.})
            Tube(M,Wire,.61,7,0.,{{X,Y+D*49.,283.},{X,Y+D*49.,345.}});
        Shell(M,{X,Y,286.},Axis::Bottom,129.,33.,8.7,2.31,Pearl,3,.71);
        for (double D:{-1.,1.})
        {
            Tube(M,S<0. ? Light:Cool,2.19,12,0.,{{X+D*7.,Y-60.,275.},{X+D*7.,Y+60.,275.}});
            Stroke(M,{X,Y+D*61.,275.},28.,4.,7.,Ivory);
        }
        for (int J=-6;J<=6;++J)
            Tube(M,Steel,.42,6,0.,{{X-15.,Y+J*9.,271.},{X+15.,Y+J*9.,271.}});
    }
}
}

inline Mesh Stage()
{
    Mesh M;
    M.Vertices.reserve(110000);
    M.Indices.reserve(405000);
    Detail::Floor(M);
    Detail::Walls(M);
    Detail::Table(M);
    Detail::Clock(M);
    Detail::Passenger(M);
    Detail::Board(M);
    Detail::Lockers(M);
    Detail::Lights(M);
    Detail::Back(M);
    Detail::Bench(M,266.,0.,0.);
    for (double S:{-1.,1.})
    {
        Detail::Bench(M,114.,352.*S,90.*S);
        Detail::Bench(M,-155.,352.*S,90.*S);
        Detail::Bench(M,-410.,319.*S,180.);
    }
    return M;
}
}
