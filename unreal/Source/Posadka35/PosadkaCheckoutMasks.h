// «Выезд до полудня». Две фигуры в контровом свете. Шарниры в см UE.
// Подошвы остаются на мокром асфальте, высота меняется через колени,
// таз и наклон корпуса. Второй остаётся у машины и следит за напарником.
#pragma once
#include "PosadkaCheckoutRun.h"
#include "PosadkaFirstCamera.h"
#include "PosadkaBronze.h"
#include "PosadkaStarletCraft.h"

namespace PosadkaCheckout::Masks
{
using PosadkaStory::Handset::Mesh;
enum Joint { Boots,Shins,Legs,Coat,Head,Left,Right,Parts };
inline constexpr int Count=2*int(Parts);
struct Move {PosadkaFirst::Point P;double Yaw=0.,Pitch=0.;};

inline Move At(const Take& V,int I)
{
    constexpr double Rad=.017453292519943295;
    const bool Rear=I>=Parts;
    const double T=std::clamp(V.Clock,0.,12.);
    const double Dip=Rear ? .31*Smooth((T-2.19)/.42):Smooth((T-2.39)/.65);
    const double Brake=Rear ? 0.:Smooth((T-3.06)/.57);
    const double Guard=Smooth((T-2.28)/.43)*(1.-Smooth((T-3.18)/.52));
    const double Yaw=Rear ? -10.:6.;
    const double Lower=6.+23.*Dip-8.*Brake,Upper=8.+36.*Dip-9.*Brake;
    const double Bend=Rear ? 4.+8.*Dip+1.1*std::sin(T*3.):10.+28.*Dip-12.*Brake;
    PosadkaFirst::Point P=Rear ? PosadkaFirst::Point{-406.,66.,-5.}:PosadkaFirst::Point{-320.,-26.,-5.};
    const auto Shift=[&](double X,double Y,double Z,double Pitch)
    {
        const double A=Pitch*Rad,F=X*std::cos(A)-Z*std::sin(A);
        P.X+=F*std::cos(Yaw*Rad)-Y*std::sin(Yaw*Rad);
        P.Y+=F*std::sin(Yaw*Rad)+Y*std::cos(Yaw*Rad);
        P.Z+=X*std::sin(A)+Z*std::cos(A);
    };
    const int J=I%Parts;
    if (J==Boots) return {P,Yaw};
    Shift(0.,0.,9.,0.);
    if (J==Shins) return {P,Yaw,-Lower};
    Shift(0.,0.,41.,-Lower);
    if (J==Legs) return {P,Yaw,Upper};
    Shift(0.,0.,42.,Upper);
    if (J==Coat) return {P,Yaw,-Bend};
    if (J==Head)
    {
        Shift(1.,0.,56.,-Bend);
        return {P,Yaw+(Rear ? -23.*Guard:9.*Brake)+2.*std::sin(3.2*T),-Bend*.39+4.*std::sin(3.*T+.1)};
    }
    const double S=J==Left ? -1.:1.;
    Shift(0.,S*20.,46.,-Bend);
    const double Reach=Rear ? (S<0 ? 16.*Guard:3.*Guard):(S>0 ? 41.*Guard:-14.*Guard);
    return {P,Yaw+S*(4.+3.*Guard),3.+Reach+.31*Bend+2.*std::sin(3.81*T+S)};
}

namespace Cloth
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStarlet::Find::Bench::Cast;
inline constexpr Point Lateral{0,1,0},Up{0,0,1};
inline constexpr Finish Sole{0x0b0c0d,.67f,.01f},Boot{0x281e1a,.44f,.025f},
    Denim{0x1b2530,.78f,.008f},Charcoal{0x151618,.73f,.02f},Rib{0x101216,.79f,.01f},
    Quilt{0x273c45,.44f,.02f},Parka{0x524d34,.71f,.012f},Reflector{0x958965,.46f,.15f},
    Knit{0x191a1c,.87f,.01f},Warm{0x75391f,.81f,.012f},Flesh{0x986045,.61f,.013f},
    Frost{0xb19b85,.45f,.01f},Leather{0x171411,.45f,.015f};
struct Row {double Z,Offset,X,Y,Fold;Finish F;};

// Профили одежды. Плавные нормали используют производные по реальным
// складкам. Ворот и манжеты завершаются под соседней деталью.
template<std::size_t N>
inline void Drapery(Mesh& M,double Side,const Row (&R)[N],int Steps=32)
{
    const auto Sample=[&](std::size_t J,int K)
    {
        const auto& L=R[J];
        const double A=2.*Pi*K/Steps;
        const double D=L.Fold*(std::cos(6.*A+.17*L.Z)+.35*std::sin(9.*A-.13*L.Z));
        return Point{L.Offset+(L.X+D)*std::cos(A),Side+(L.Y+D)*std::sin(A),L.Z};
    };
    const auto Span=Mesh::Index(Steps);
    for (std::size_t J=0;J<N;++J)
    {
        const auto Base=Mesh::Index(M.Vertices.size());
        for (int K=0;K<Steps;++K)
        {
            const Point H=Minus(Sample(std::min(J+1,N-1),K),Sample(J ? J-1:J,K));
            M.Add(Sample(J,K),Unit(Cross(Minus(Sample(J,K+1),Sample(J,K-1)),H)),R[J].F);
            if (J)
            {
                const auto A=Base+K,B=Base+(K+1)%Steps;
                M.Indices.insert(M.Indices.end(),{A-Span,A,B,B-Span,A-Span,B});
            }
        }
    }
}
inline void Feet(Mesh& M,double Y)
{
    const Row Profile[]={{0,4,12.5,5.05,0,Sole},{.3,4,13.6,5.66,0,Sole},
        {2.1,4,13.8,5.74,0,Sole},{2.35,4,13.6,5.7,0,Dull},{2.66,4,13.45,5.5,0,Boot},
        {5,4,12.75,5.38,.07,Boot},{7,2,10.72,5.36,.08,Boot},{9,.5,8.7,5.62,.09,Boot},
        {12,0,7.14,5.97,.12,Boot},{16,0,7,6,.12,Boot},{16.7,0,7.24,6.14,.06,Leather},
        {17,0,6.1,5.12,.08,Leather}};
    Drapery(M,Y,Profile,26);
    for (int I=0;I<4;++I)
    {
        const double X=12.1-I*1.44,Z=6.87+I*1.54;
        Tube(M,Ink,.19,6,1.3,{{X-.4,Y-3.1,Z-.2},{X+1.1,Y,Z+.38},{X-.95,Y+3.1,Z+.67}});
    }
}
inline void LowerBody(Mesh& M,int J,bool Rear)
{
    const Finish Pant=Rear ? Denim:Charcoal;
    for (double S:{-1.,1.})
    {
        const double Y=S*11.;
        if (J==Boots) Feet(M,Y);
        if (J==Shins)
        {
            const Row Rows[]={{2,0,6,6,.29,Ink},{3,0,7.23,7.1,.17,Pant},{5,0,7,6.9,.26,Pant},
                {6,0,7.42,7,.26,Pant},{7,0,7,6.8,.26,Pant},{9,-.4,7.82,7.3,.42,Pant},
                {12,-.5,7.3,7.5,.36,Pant},{20,-.7,8.25,7.8,.37,Pant},{28,-.9,8.95,8.5,.43,Pant},
                {33,0,8.2,8.1,.43,Pant},{36,.4,8.52,8.3,.21,Pant},{38,.4,9.25,8.8,.4,Pant},
                {43,.34,9.1,8.54,.21,Pant},{46,.21,6.1,6,.24,Pant},{47,0,1.1,1.,0,Pant}};
            Drapery(M,Y,Rows,28);
        }
        if (J==Legs)
        {
            const Row Rows[]={{-5,0,.62,.72,0,Pant},{-4,0,5,6,.19,Pant},{-1,0,8.1,8,.14,Pant},
                {1,.5,9.3,8.72,.31,Pant},{3,0,8.81,8.7,.39,Pant},{5,0,9.31,9,.48,Pant},
                {9,.5,9.1,8.8,.49,Pant},{19,.9,10,9,.32,Pant},{26,1,11,10,.41,Pant},
                {33,.25,11.75,10.2,.43,Pant},{42,-.6,11.46,10.8,.45,Pant},{48,-1,8.5,9,.19,Pant}};
            Drapery(M,Y,Rows,28);
            Tube(M,Ink,.23,6,1.4,{{1.,Y*1.82,2},{1.,Y*1.85,16},{1.4,Y*1.94,25},{0.,Y*1.98,36}});
        }
    }
}
inline void Jacket(Mesh& M,bool Rear)
{
    const Finish Main=Rear ? Parka:Quilt;
    const Row Profile[]={{-10,0,10.1,14,.17,Ink},{-9,-.2,14.1,21,.42,Rib},
        {-6,0,14.5,21.2,.44,Rib},{-4,-.2,15.8,22.5,.55,Main},{-.8,0,16.3,22.68,.55,Main},
        {3,0,16.1,22.8,.63,Main},{5,.2,15.15,21.55,.42,Main},{7,.7,15.93,21.91,.5,Main},
        {13,1,15.5,21.45,.44,Main},{15,.9,14.7,20.92,.51,Main},{18,.8,15.33,21.2,.57,Main},
        {24,.6,15.47,21.13,.46,Main},{26,.7,14.9,20.4,.43,Main},{28,.72,15.73,21,.54,Main},
        {34,.75,15.5,21.4,.37,Main},{36,.6,14.6,20.62,.37,Main},{38,.4,15.28,21.42,.42,Main},
        {40,0,14.78,22,.37,Main},{43,0,14.2,22.5,.2,Rear ? Reflector:Main},
        {45,-.5,13.47,22.9,.19,Main},{48,-1,12.32,22.2,.26,Main},{51,-1.8,11.45,18.32,.28,Main},
        {53,-1,10.6,13.45,.34,Main},{55,-.23,10.75,11.25,.33,Main},
        {57,-.4,10.69,11.02,.42,Main},{57.6,0,8.8,9.25,.23,Rib}};
    Drapery(M,0,Profile,52);
    Tube(M,Rib,.79,7,2,{{14.,0,-6},{16.93,0,2},{16.3,0,15},{16.53,0,32},{14.91,0,41},{10.98,0,53}});
    for (double S:{-1.,1.})
    {
        Tube(M,Rib,.62,7,2.,{{11.7,15.*S,3.},{13.3,12.6*S,10.},{14.4,10.4*S,16.}});
        Tube(M,Rear ? Rib:Reflector,.24,7,2.,{{11.93,15.*S,3.},{13.64,12.6*S,10.},{14.81,10.4*S,16.}});
        Cast(M,Main,{-9.,11.*S,36.},{-4.,9.*S,60.},Lateral,{-3.,0.,1.},6.,5.,0.,12,18);
    }
    Cast(M,Main,{-7.,-14.,50.},{-7.,14.,50.},Up,{-7.3,0.,.12},11.,6.,0.,13,19);
    Cast(M,Steel,{14.2,.9,40.3},{13.38,.9,44.6},Lateral,{.85,0,0},.75,.43,0.,6,8);
}
inline void Hood(Mesh& M,bool Rear)
{
    const Row Profile[]={{-6,0,6.2,6.03,.11,Knit},{.2,.27,7.5,7.42,.18,Knit},{2.1,.6,8.4,7.27,.22,Knit},
        {4.9,2.6,9.53,7.79,.16,Knit},{6.51,2.45,10.76,7.99,.18,Knit},{8.5,1.93,11.04,8.2,.15,Knit},
        {10.1,1.71,11.06,8.35,.11,Knit},{12,1.51,11.51,8.41,.16,Knit},{13.76,1.01,11.51,8.37,.1,Rib},
        {15.43,.38,10.67,8.12,.09,Rib},{17.72,.13,10.82,8.31,.08,Rib},{19,.28,11.17,8.53,.13,Knit},
        {21,.28,11.,8.43,.13,Knit},{23.9,0,10.61,8.46,.11,Knit},{26.7,-.5,9.05,7.2,.08,Knit},
        {28.6,-1,6.61,5.17,.09,Knit},{29.9,-1,3.3,2.6,.05,Knit},{30.34,-1,.07,.05,0,Knit}};
    Drapery(M,0,Profile,42);
    Cast(M,Knit,{11.64,0.,10.},{10.61,0.,17.43},Lateral,{.93,0.,0.},2.24,1.86,.16,10,16);
    for (double S:{-1.,1.})
    {
        // Узкая прорезь с вязаным кантом и затенёнными надбровьями.
        Cast(M,Flesh,{11.,0.,16.07},{7.63,6.72*S,16.39},Up,{.53,0,0},1.84,.88,0.,9,18);
        Cast(M,Frost,{11.31,1.82*S,16.03},{10.16,4.94*S,16.21},Up,{.52,0,0},.45,.39,0.,8,12);
        Cast(M,Leather,{11.49,3.18*S,15.61},{11.49,3.18*S,16.68},Lateral,{},.48,.32,0.,6,10);
        Tube(M,Charcoal,.145,7,1.52,{{11.,.6*S,17.43},{11.12,3.1*S,18.03},{7.91,6.81*S,16.4},
            {11.4,3.7*S,14.56},{12.29,.69*S,14.49}});
    }
    if (Rear)
    {
        const Row Beanie[]={{18.5,0,11.46,9.31,.16,Warm},{19.3,0,11.84,9.62,.16,Warm},{22.99,0,11.88,9.6,.19,Warm},
            {23.46,0,11.18,9.23,.21,Warm},{26,-.6,11.37,9.12,.26,Warm},{29,-1.36,10.,8.,.27,Warm},
            {31.11,-2.,8.17,6.71,.12,Warm},{32.62,-3,5.72,4.6,.09,Warm},{33.63,-3,.13,.14,0,Warm}};
        Drapery(M,0,Beanie,42);
    }
}
inline void Sleeve(Mesh& M,bool Rear,double S)
{
    const Finish Main=Rear ? Parka:Quilt;
    const bool Bent=S>0;
    const double X=Bent ? 19.:9.,Z=Bent ? -25.:-32.,Y=3.6*S;
    Cast(M,Main,{1.,0.,8.3},{-5.,Y,-26.},Lateral,{-1.5,S*1.91,0},10.1,10.34,.06,16,22);
    Cast(M,Main,{-4.,Y,-12.},{X+2.,Y,Z-1.},Lateral,{0,S*1.1,-2.7},8.43,8.93,.15,15,20);
    Cast(M,Main,{X*.39,Y,Z+6.1},{X+6.,Y,Z-3.82},Lateral,{},6.83,7.12,.09,11,18);
    Cast(M,Rib,{X-2.,Y,Z+1.},{X+7.,Y,Z-4.51},Lateral,{},5.8,5.9,.12,10,16);
    Cast(M,Leather,{X+1.,Y,Z-1.},{X+15.,Y,Z-7.},Lateral,{},4.8,3.52,.07,11,15);
    for (int J=0;J<4;++J)
    {
        const double Side=Y+S*1.93*(J-1.5);
        Cast(M,Leather,{X+9.,Side,Z-5.},{X+19.-.82*std::abs(J-1),Side,Z-10.},
            Lateral,{1.,0.,.64},1.11,1.39,0.,7,10);
    }
    Cast(M,Leather,{X+4.,Y-3.04*S,Z-4.},{X+12.,Y-5.43*S,Z-4.7},Lateral,{},1.36,1.55,0.,8,12);
    Tube(M,Rear ? Reflector:Rib,.39,6,1.,{{3.,S*6.,2.},{-2.,S*14.1,-10.},{-6.,S*12.,-16.}});
}
}
inline Mesh Make(int I)
{
    Mesh M;
    if (I<0 || I>=Count) return M;
    const int J=I%Parts;
    const bool Rear=I>=Parts;
    if (J<=Legs) Cloth::LowerBody(M,J,Rear);
    else if (J==Coat) Cloth::Jacket(M,Rear);
    else if (J==Head) Cloth::Hood(M,Rear);
    else Cloth::Sleeve(M,Rear,J==Left ? -1.:1.);
    return M;
}
}
