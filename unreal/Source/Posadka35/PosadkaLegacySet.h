// №93. Последний взнос. Отдельные сетки стен, подвижной траверсы и двух ключей.
// Начало координат и посадка Читырки те же, что у проходной.
#pragma once
#include "PosadkaLegacyStage.h"
#include "PosadkaSummitDeck.h"

namespace PosadkaLegacy
{
namespace Shop
{
using namespace PosadkaSummit::Deck::Detail;
using PosadkaStory::Handset::Mesh;
constexpr Finish Wash{0x94937c,.87f,.01f},Enamel{0x195558,.43f,.21f},
    Grind{0x51483b,.85f,.05f},LiftPaint{0x8b1b0c,.41f,.25f},Ray{0xe8f4fc,.22f,.08f};

// Заезд строго вдоль направляющих. Шины полируют бетон, под мотором
// остаются небольшие масляные ореолы. Пигмент и блик на одной поверхности.
inline void Floor(Mesh& M,Noise& N)
{
    constexpr int W=118,H=140;
    const auto Bell=[](double V){return std::exp(-V*V);};
    for (int J=0;J<=H;++J) for (int I=0;I<=W;++I)
    {
        const double X=256.+7.*I,Y=239.-7.*J;
        const double Track=Bell((std::abs(X-640.)-71.-1.8*std::sin(Y*.022))/10.)*
            std::clamp((65.-Y)/34.,0.,1.);
        const double Dust=Bell((X-640.)/80.)*Bell((Y+80.)/209.);
        const double Oil=Bell((X-632.)/33.)*Bell((Y+222.)/29.);
        const double Stain=.36*Track+.39*Oil+.27*Dust;
        const auto F=Tone(Slab,.81+.25*N.Next()+.07*std::sin(.051*X+.025*Y)-Stain);
        const auto K=Mesh::Index(M.Vertices.size());
        M.Add({X,Y,0.},Unit({.067*(N.Next()-.5),.067*(N.Next()-.5),1.}),
            {F.RGB,float(.68+.14*N.Next()-.46*Stain-.25*Oil),.014f});
        if (I && J) M.Indices.insert(M.Indices.end(),{K-W-2,K,K-1,K-W-2,K-W-1,K});
    }
    for (double Y:{-438.,-283.,-100.,107.}) Stroke(M,{646.,Y,.016},761.,.62,.032,Mastic);
    for (double X:{408.,640.,859.}) Stroke(M,{X,-152.,.014},.67,781.,.027,Mastic);
    for (double D:{-1.,1.}) for (int I=0;I<80;++I)
    {
        const double Y=-451.+6.5*I,X=640.+D*(100.+.2*N.Next());
        if (N.Next()>.11) Stroke(M,{X,Y,.047},3.3+N.Next(),3.+3.45*N.Next(),.018,Tone(Ochre,.43+.37*N.Next()));
    }
    for (int I=0;I<94;++I)
    {
        const double X=570.+N.Next()*15.,Y=-370.+N.Next()*193.;
        Stroke(M,{X,Y,.04+I*.00023},.08+.34*N.Next(),3.+11.*N.Next(),.012,Tone(Wet,.74+.51*N.Next()));
    }
    Stroke(M,{640.,-342.,.06},207.,13.,.085,Frame);
    for (int I=0;I<63;++I) Stroke(M,{539.+I*3.26,-342.,.18},1.76,12.2,.18,Tone(Zinc,.52+.39*N.Next()));
}

inline void Walls(Mesh& M,Noise& N)
{
    Stroke(M,{643.,245.,171.},800.,8.,342.,Grind);
    Stroke(M,{1030.,-148.,170.},14.,792.,340.,Enamel);
    Stroke(M,{643.,-152.,343.},798.,809.,9.,Frame);
    for (int J=0;J<38;++J)
    {
        const double Z=4.5+J*9.;
        for (int I=0;I<31;++I)
        {
            const double X=255.+I*26.+13.*(J%2);
            const bool Behind=X>472. && X<568. && Z>118. && Z<181.;
            const double Gap=Behind ? 0.:N.Next()*.55;
            Stroke(M,{X,240.+Gap,Z},25.42,2.,8.52,
                Tone(J<14 ? Enamel:J==14 ? Flax:Wash,.74+.24*N.Next()));
        }
    }
    for (double Z:{39.,203.,208.})
    {
        Tube(M,Zinc,Z==39. ? 3.:1.27,12,12.,{{273.,-500.,Z},{273.,232.,Z},{1009.,232.,Z},{1009.,-546.,Z}});
        for (int I=0;I<7;++I) Stroke(M,{357.+97.*I,234.,Z},3.2,9.9,Z==39. ? 8.:4.,Frame);
    }
    Tube(M,Wire,1.,12,4.,{{467.,234.,80.},{467.,234.,208.},{872.,234.,208.}});
    for (double Z:{106.,150.,188.}) Stroke(M,{467.,236.,Z},4.,6.8,2.2,Zinc);
    // Два ряда трубчатых светильников и свет из узких окон под потолком.
    for (double Y:{-386.,-210.,-34.,142.})
    {
        Stroke(M,{643.,Y,317.},801.,9.,20.,Enamel);
        Stroke(M,{643.,Y,306.},801.,15.,2.,Steel);
        for (double X:{458.,779.})
        {
            Stroke(M,{X,Y,292.},137.,19.,5.,Trim);
            for (double D:{-1.,1.})
            {
                Tube(M,Wire,.55,8,0.,{{X+55.*D,Y,294.},{X+55.*D,Y,309.}});
                Tube(M,Ray,1.7,16,0.,{{X-66.,Y+D*4.,288.},{X+66.,Y+D*4.,288.}});
            }
        }
        Stroke(M,{1019.,Y,215.},9.,132.,107.,Frame);
        for (int J=0;J<4;++J) for (int I=0;I<3;++I)
            Stroke(M,{1014.,Y-47.+31.*J,182.+33.*I},2.,29.,30.,Tone(Ray,.34+.25*N.Next()));
    }
}

inline void Post(Mesh& M,double D,Noise& N)
{
    const double X=640.+D*143.;
    Shell(M,{X,-65.,.02},Axis::Top,55.,42.,2.6,3.,Frame,4,.33);
    for (double A:{-1.,1.}) for (double B:{-1.,1.})
    {
        const double Y=-65.+21.*B;
        Tube(M,Nickel,1.9,6,0.,{{X+A*15.,Y,2.5},{X+A*15.,Y,4.9}});
    }
    Shell(M,{X,-65.,2.52},Axis::Top,31.,24.,288.,1.4,LiftPaint,4,.5);
    Stroke(M,{X,-80.7,146.},13.,1.5,267.,Tone(LiftPaint,.69));
    Stroke(M,{X-12.*D,-65.,146.},2.,17.,275.,Frame);
    for (double Y:{-72.,-58.}) Tube(M,Nickel,1.75,14,0.,{{X-13.*D,Y,3.},{X-13.*D,Y,289.}});
    for (int I=0;I<26;++I) Stroke(M,{X-12.7*D,-65.,26.+10.*I},2.4,4.,2.8,Zinc);
    for (int I=0;I<36;++I)
        Stroke(M,{X+(N.Next()-.5)*10.,-81.52,18.+N.Next()*118.},.14+.41*N.Next(),.19,.2+N.Next()*3.5,
            N.Next()<.51 ? Patina:Steel);
    Stroke(M,{X,-83.,157.},15.,6.,26.,Zinc);
    for (int I=0;I<3;++I)
    {
        const double Z=150.+7.*I;
        Tube(M,Frame,2.35,16,0.,{{X,-86.,Z},{X,-87.,Z}});
        Tube(M,I==2 ? Scarlet:I==0 ? Enamel:Amber,1.84,20,0.,{{X,-87.,Z},{X,-89.,Z}});
    }
    Tube(M,Rubber,1.36,10,14.,{{X,-82.,145.},{X,-82.,119.},{X+D*21.,-82.,119.},
        {X+D*21.,-65.,120.},{X+D*21.,-65.,218.},{X,-65.,218.}});
    for (double Z:{55.,65.,75.}) Stroke(M,{X,-81.65,Z},11.,.53,4.,Ochre);
}

inline void Carriage(Mesh& M,double D)
{
    const double X=640.+143.*D,Base=X-D*20.;
    Shell(M,{Base,-65.,9.},Axis::Top,35.,11.,47.,1.1,LiftPaint,4,.25);
    for (double B:{-1.,1.})
    {
        const double Y=-65.+B*13.,EndX=640.+D*67.,EndY=-65.+B*71.;
        const double DX=EndX-Base,DY=EndY-Y,Length=std::hypot(DX,DY);
        const auto K=M.Vertices.size();
        Shell(M,{22.,0.,7.},Axis::Top,12.,53.,7.,2.,Ochre,4,.39);
        Shell(M,{Length-15.,0.,8.1},Axis::Top,9.,42.,4.8,1.5,Steel,3,.33);
        for (double Z:{7.,13.}) Stroke(M,{19.,-5.6,Z},22.,.81,.7,Tone(Ochre,.67));
        Tube(M,Nickel,3.,16,0.,{{0.,0.,6.55},{0.,0.,21.}});
        Tube(M,Frame,3.5,6,0.,{{0.,0.,21.},{0.,0.,22.5}});
        Yaw(M,K,{Base,Y,0.},std::atan2(DY,DX)*180./Pi);
        Tube(M,Frame,3.1,18,0.,{{EndX,EndY,7.},{EndX,EndY,18.}});
        for (int I=0;I<5;++I)
        {
            const double Z=13.+.96*I;
            Tube(M,Zinc,3.36,18,0.,{{EndX,EndY,Z},{EndX,EndY,Z+.49}});
        }
        Tube(M,Steel,6.,28,0.,{{EndX,EndY,17.8},{EndX,EndY,19.}});
        Tube(M,Rubber,6.4,28,0.,{{EndX,EndY,19.},{EndX,EndY,17.9+Droop}});
    }
}

inline void Bench(Mesh& M,Noise& N)
{
    Stroke(M,{727.,204.,90.},225.,61.,7.,Walnut);
    Stroke(M,{727.,203.,94.},228.,62.,1.4,Zinc);
    for (double X:{623.,831.}) for (double Y:{180.,227.})
        Stroke(M,{X,Y,44.},6.,6.,88.,Frame);
    Stroke(M,{728.,232.,162.},209.,8.,109.,Frame);
    for (int I=0;I<12;++I)
    {
        const double X=658.+I*10.,Z=190.-1.1*I;
        Tube(M,Zinc,1.29,12,0.,{{X,224.,Z},{X,224.,134.+1.9*I}});
        Tube(M,Steel,3.-I*.07,6,0.,{{X,224.,Z},{X,227.,Z}});
        Tube(M,Nickel,2.32,8,0.,{{X,225.,Z},{X,222.,Z}});
    }
    for (int I=0;I<6;++I)
    {
        const double X=787.+14.*(I%3),Y=201.+14.*(I/3),H=109.+22.*N.Next();
        Tube(M,I%2 ? Record:Enamel,6.,18,0.,{{X,Y,94.7},{X,Y,H}});
        Tube(M,Flax,6.11,18,0.,{{X,Y,99.},{X,Y,106.}});
        Tube(M,Trim,3.5,16,0.,{{X,Y,H},{X,Y,H+3.}});
    }
    for (int I=0;I<7;++I)
    {
        const double Z=11.+11.*I;
        Shell(M,{687.,205.,Z-5.3},Axis::Top,54.,88.,10.6,1.,LiftPaint,3,.37);
        Stroke(M,{687.,177.,Z},66.,3.,2.5,Zinc);
    }
    for (int I=0;I<10;++I)
    {
        const double X=686.+6.8*I;
        Tube(M,Nickel,1.7+.09*I,14,0.,{{X,182.,94.7},{X,182.,99.+.4*I}});
    }
    for (int I=0;I<3;++I)
    {
        const double Z=18.+23.*I;
        Shell(M,{937.,174.,Z-11.},Axis::Top,76.,76.,23.,38.,Rubber,10,6.);
        for (int J=0;J<5;++J)
            Tube(M,Bakelite,38.24,48,0.,{{937.,174.,Z+J*3.-6.},{937.,174.,Z+J*3.-5.1}});
    }
}
}

inline PosadkaStory::Handset::Mesh Part(int I)
{
    using namespace Shop;
    if (I==Board) return Keys::Board();
    if (I==First || I==Second) return Keys::Key(I==Second);
    Mesh M;
    if (I==Arms)
    {
        for (double D:{-1.,1.}) Carriage(M,D);
    }
    if (I==Bay)
    {
        Noise N{93452};
        Floor(M,N);Walls(M,N);
        for (double D:{-1.,1.}) Post(M,D,N);
        Bench(M,N);
    }
    return M;
}
}
