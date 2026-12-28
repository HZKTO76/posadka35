// ВАЗ-2110. Накладка задней кромки и крыло на двух литых стойках.
// Все поверхности вместе с крепежом остаются на крышке багажника.
#pragma once
#include "P35Samara.h"
#include "P35SpoilerProfile.h"
#include "P35TenBoot.h"

namespace PosadkaBake::TenAero
{
using Coachwork::FrontTrim::Finish;
using Coachwork::Step;
using Coachwork::V3;
using TenBoot::Enamel;
using Vintage::Grid;
using Vintage::Point;

using SpoilerProfile::Bolt;
using SpoilerProfile::Collar;
using SpoilerProfile::Metal;
using SpoilerProfile::Span;
using SpoilerProfile::Tau;
constexpr Finish Rubber{0x040505,.63f,.01f},Moulding{0x101213,.34f,.06f};

inline bool Lip(const FRefinedSection& Lid,FRefinedSection& Skin,FRefinedSection& Trim)
{
    // Каждую полосу ленты прижимаем к реальным треугольникам штамповки.
    // На концах хорда сужается, сохраняя зазор до водостока крышки.
    constexpr double Chord[]={0.,.32,1.02,2.46,4.82,7.58,10.39,10.91};
    constexpr int N=96,Last=int(std::size(Chord))-1;
    struct Station { double X,Y,W,H,Z[Last+1]; };
    Station Lines[N+1];
    for (int I=0;I<=N;++I)
    {
        const double T=std::sin(std::numbers::pi*(double(I)/N-.5)),R=std::abs(T);
        const double Taper=Step(.69,1.,R),Round=Step(.944,1.,R);
        auto& A=Lines[I];
        A.Y=54.1*T;
        A.W=1.-.19*Taper-.47*Round;
        A.H=1.-.28*Taper-.48*Round;
        A.X=-202.31+.00194*A.Y*A.Y+4.38*(1.-A.W);
        for (int J=0;J<=Last;++J)
        {
            A.Z[J]=Samara::Support(Lid,A.X+A.W*Chord[J],A.Y);
            if (A.Z[J]<94. || A.Z[J]>100.) return false;
        }
    }
    struct Seal {int I; double X,H;};
    constexpr Seal Pad[]={{1,0.,-.065},{2,0.,-.065},{3,0.,-.065},{4,0.,-.065},{5,0.,-.065},
        {6,0.,-.065},{6,.061,.031},{6,.049,.174},{6,-.08,.241},
        {5,0.,.241},{4,0.,.241},{3,0.,.241},{2,0.,.241},{1,.08,.241},
        {1,-.035,.165},{1,-.064,.04},{1,0.,-.065}};
    Span(Trim,N,int(std::size(Pad))-1,[&](int I,int J,double,double)
    {
        const auto& A=Lines[I];
        const auto P=J<0 ? Seal{4,0.,.10} : Pad[J];
        return Metal({A.X+(Chord[P.I]+P.X)*A.W,A.Y,A.Z[P.I]+P.H},Rubber);
    });
    // Передний носок закруглён вплотную к крышке. Верхняя поверхность
    // поднимается к отогнутой кромке с плавным переходом через радиус.
    struct Section {double X,H;};
    constexpr Section Roll[]={{11.14,.09},{11.22,.23},{11.14,.38},{10.84,.49},
        {10.1,.58},{8.67,.66},{6.81,.82},{4.47,1.22},{2.43,1.84},
        {.57,2.62},{-.68,3.12},{-1.42,3.27},{-1.92,3.23},{-2.21,3.04},
        {-2.31,2.72},{-2.21,2.17},{-1.88,1.39},{-1.24,.68},{-.59,.21},{-.2,.035},{0.,0.}};
    Span(Skin,N,Last+int(std::size(Roll)),[&](int I,int J,double U,double V)
    {
        const auto& A=Lines[I];
        if (J>=0 && J<=Last) return Enamel({A.X+Chord[J]*A.W,A.Y,A.Z[J]+.136},U,V);
        const auto P=J<0 ? Section{3.1,.9} : Roll[J-Last-1];
        const double Stance=Step(-.3,1.6,P.X);
        const double Rise=std::lerp(.79,A.Z[Last]-A.Z[0],Stance);
        const double Z=A.Z[0]+.136+Rise*std::clamp(P.X/10.91,-.12,1.)+A.H*P.H;
        return Enamel({A.X+P.X*A.W,A.Y,Z},U,V);
    });
    return true;
}

inline void Blade(FRefinedSection& Skin)
{
    // Выпуклый профиль заводского крыла. Задняя грань с тонким отгибом,
    // передняя кромка круглая, консоли к концам опускаются над крыльями.
    struct Section {double X,Z;};
    constexpr Section Airfoil[]={{0.,.04},{.09,-.27},{.38,-.48},{1.03,-.63},
        {2.89,-.91},{5.83,-1.27},{9.18,-1.54},{12.63,-1.58},{14.59,-1.43},
        {15.95,-1.19},{16.83,-.85},{17.26,-.48},{17.43,-.11},{17.42,.24},
        {17.22,.59},{16.77,.88},{15.85,1.14},{14.35,1.32},{12.22,1.42},
        {9.94,1.48},{7.27,1.59},{5.14,1.83},{2.68,2.14},{1.44,2.21},
        {.79,2.17},{.31,2.04},{.08,1.78},{0.,1.36},{0.,.04}};
    Span(Skin,120,int(std::size(Airfoil))-1,[&](int,int J,double U,double V)
    {
        const auto P=J<0 ? Section{8.1,.06} : Airfoil[J];
        const double T=std::sin(std::numbers::pi*(U-.5)),R=std::abs(T);
        const double Droop=Step(.646,1.,R),Round=Step(.945,1.,R);
        const double X=std::lerp(P.X,8.1,.06*Droop+.68*Round);
        return Enamel({-205.39+7.64*T*T+.98*Droop+X,63.6*T,
            109.02-1.96*T*T-2.77*Droop+P.Z*(1.-.54*Round)+.061*Droop*(X-8.)},U,V);
    });
}

inline bool Stand(int S,const FRefinedSection& Lid,const FRefinedSection& Underside,
                  FRefinedSection& Skin,FRefinedSection& Trim)
{
    // Подошва охватывает обе точки крепления. Под верхним фланцем
    // снимаем вторую группу отметок с нижней стороны готового пера.
    constexpr int N=48;
    constexpr double X=-189.63,Y=46.7;
    struct Bearing {double A,B,L,H;};
    Bearing Marks[N+1];
    for (int I=0;I<=N;++I)
    {
        const double Angle=Tau*(I%N)/N;
        const auto Round=[](double T){ return std::copysign(std::pow(std::abs(T),.756),T); };
        const double A=Round(std::cos(Angle)),B=Round(std::sin(Angle));
        const double Lower=Samara::Support(Lid,X+7.77*A,S*(Y+2.65*B));
        const double Upper=120.-Samara::Support(Underside,-191.55+5.97*A,S*(50.81+2.47*B));
        if (Lower<95. || Lower>101. || Upper<102. || Upper>109.) return false;
        Marks[I]={A,B,Lower,Upper};
    }
    const double Center=Samara::Support(Lid,X,S*Y);
    struct Base {double W,H; Finish F;};
    constexpr Base Pad[]={{.993,-.074,Rubber},{1.,.028,Rubber},{1.,.162,Rubber},
        {.987,.247,Rubber},{.966,.279,Moulding},{.948,.431,Moulding},
        {.916,.556,Moulding},{.862,.598,Moulding},{.632,.598,Moulding},{.42,.598,Moulding}};
    Collar(Trim,N,int(std::size(Pad))-1,S<0,[&](double U,double V)
    {
        const auto [A,B,L,H]=Marks[std::lround(N*U)];
        const auto P=Pad[std::lround(V*(std::size(Pad)-1))];
        const double Z=std::lerp(Center,L,P.W);
        return Metal({X+7.77*P.W*A,S*(Y+2.65*P.W*B),Z+P.H},P.F);
    });
    struct Section {double T,Shift,W,B;};
    constexpr Section Pylon[]={{.047,0.,4.85,2.13},{.078,.007,4.77,2.08},
        {.12,.028,4.45,1.93},{.18,.077,4.09,1.76},{.28,.173,3.83,1.56},
        {.44,.372,3.78,1.49},{.62,.616,3.99,1.54},{.78,.819,4.44,1.75},
        {.869,.925,5.01,2.04},{.913,.97,5.54,2.29},{.95,.99,5.83,2.41},
        {.981,1.,5.97,2.47},{1.012,1.,5.97,2.47}};
    Collar(Skin,N,int(std::size(Pylon))-1,S<0,[&](double U,double V)
    {
        const auto [A,B,L,H]=Marks[std::lround(N*U)];
        const auto [T,F,W,D]=Pylon[std::lround(V*(std::size(Pylon)-1))];
        const double Z=std::lerp(L-.36*A,H,T);
        return Enamel({std::lerp(X,-191.55,F)+W*A,S*(std::lerp(Y,50.81,F)+D*B),Z},U,V);
    });
    Collar(Trim,N,4,S<0,[&](double U,double V)
    {
        const auto P=Marks[std::lround(N*U)];
        const double W=1.+.025*std::sin(std::numbers::pi*V);
        return Metal({-191.55+5.97*P.A*W,S*(50.81+2.47*P.B*W),P.H-.214+.327*V},Rubber);
    });
    for (int E:{-1,1})
    {
        const double R=X+E*5.92;
        const auto Z=[&](double D){return Samara::Support(Lid,R+D,S*Y);};
        Bolt(Trim,{R,S*Y,Z(0.)+.602},(Z(.6)-Z(-.6))/1.2);
    }
    return true;
}

inline bool Build(int Style,FRefinedSection& Skin,FRefinedSection& Trim)
{
    if (!Style) return true;
    if (Style<1 || Style>2 || Skin.Indices.empty()) return false;
    FRefinedSection Paint,Hardware;
    if (Style==1)
    {
        if (!Lip(Skin,Paint,Hardware)) return false;
    }
    else
    {
        Blade(Paint);
        auto Under=Paint;
        for (auto& V:Under.Vertices) V.Position[2]=120.f-V.Position[2];
        for (int S:{-1,1}) if (!Stand(S,Skin,Under,Paint,Hardware)) return false;
    }
    const auto Append=[](FRefinedSection& To,const FRefinedSection& From)
    {
        const auto Start=std::uint32_t(To.Vertices.size());
        To.Vertices.insert(To.Vertices.end(),From.Vertices.begin(),From.Vertices.end());
        for (auto I:From.Indices) To.Indices.push_back(Start+I);
    };
    Append(Skin,Paint);
    Append(Trim,Hardware);
    return true;
}
}
