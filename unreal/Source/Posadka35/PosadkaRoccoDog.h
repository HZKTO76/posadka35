// Рокко. Статические секции служебной немецкой овчарки и фурнитура ошейника.
// Все поверхности заданы в стойке. При создании переводим их к осям суставов.
#pragma once
#include "PosadkaRoccoDogPose.h"
#include "PosadkaRoccoCoat.h"
#include "PosadkaRoccoDogHead.h"

namespace PosadkaRocco::Dog
{
using PosadkaStory::Handset::Mesh;
namespace Anatomy
{
using namespace Coat;

inline Finish Saddle(Point P)
{
    const double X=P.X,Y=std::abs(P.Y),Z=P.Z;
    const double Border=36.2+4.3*std::cos(.117*(X+14.))+4.2*Blend(12.,30.,X)
                       +.92*std::sin(1.24*X+.91*Y)+.57*std::sin(3.*Y+X);
    const double Top=Blend(Border-2.5,Border+1.8,Z);
    const auto Belly=Mix(Straw,Ochre,Blend(30.,42.,Z));
    const auto Dark=Mix(Sable,Soot,Blend(39.,54.,Z));
    return Mix(Mix(Belly,Rust,Blend(Border-6.,Border,Z)*.72),Dark,Top);
}
inline void Trunk(Mesh& M)
{
    // Поясница подтянута, грудина опущена до локтя. От холки к крестцу
    // линия спины снижается, таз остаётся ниже поясницы.
    Loft(M,0.,76,5,{
        {-33.,44.,.44,1.4},{-32.,44.,5.,5.4},{-29.,45.,8.6,9.1},
        {-23.,46.5,9.6,11.3},{-15.,47.5,8.7,11.3},{-9.,46.9,8.9,12.3},
        {0.,45.2,10.8,14.8},{9.,44.5,12.,16.5},{16.,44.9,11.7,17.1},
        {22.,44.,10.8,16.3},{27.,43.6,9.4,13.3},{31.,44.5,7.1,9.8},
        {33.,45.6,4.5,6.8},{33.8,46.1,.5,.61}},
        Saddle,{{-1.,0.,-.52},2.12,2.3});
}

inline void Collar(Mesh& M)
{
    constexpr Finish Leather{0x230e07,.58f,0.f},EdgeDye{0x100806,.64f,0.f},
        Flax{0x986343,.85f,0.f},Chrome{0x706b5f,.32f,.84f},Brass{0x935423,.38f,.82f};
    const auto Begin=M.Vertices.size();
    // Координата X проходит вдоль шеи, Z направлена от гортани к загривку.
    const auto Band=[&](double Centre,double Half,double Raise,double Thickness,Finish F)
    {
        Skin(M,88,24,[=](double U,double C,double S)
        {
            const double A=2.*Pi*U;
            const auto Round=[](double V){return std::copysign(std::pow(std::abs(V),.46),V);};
            const double X=Centre+Half*Round(std::sin(A)),D=Raise+Thickness*Round(std::cos(A))-.18*X;
            return Point{X,C*(9.61+D),S*(11.67+D)};
        },Plain(F),{},true);
    };
    Band(0.,2.33,0.,.35,Leather);
    for (double Side:{-1.,1.})
    {
        Band(2.15*Side,.18,.26,.16,EdgeDye);
        Band(1.79*Side,.052,.34,.055,Flax);
        for (int J=-2;J<=2;++J)
        {
            const double A=.192*J;
            Oval(M,{.12,Side*9.93*std::cos(A),11.99*std::sin(A)},
                 {.39,.183,.39},Brass,16,7);
        }
    }
    // Прошитый двойной конец, пряжка с язычком и латунные хольнитены.
    Tube(M,Chrome,.21,10,.48,{{-2.47,9.85,-2.91},{-2.47,10.66,2.91},{2.47,9.82,2.91},
                                {2.47,9.19,-2.91},{-2.47,9.85,-2.91}});
    Tube(M,Chrome,.155,10,.13,{{.1,9.77,-2.94},{.1,10.23,.15},{.1,9.93,1.89}});
    Tube(M,EdgeDye,.24,12,.63,{{-2.51,-8.62,5.63},{-2.51,-10.,5.63},
                                 {2.52,-9.11,5.63},{2.52,-7.56,5.63}});
    // Подвесное кольцо и жетон с завальцованной кромкой.
    Skin(M,40,10,[](double U,double C,double S)
    {
        const double A=2.*Pi*U,R=1.33+.159*std::cos(A);
        return Point{-.78+.159*std::sin(A),R*C,-12.72+R*S};
    },Plain(Chrome),{},true);
    const auto Rotate=[](Point P)->Point
    {
        constexpr double D=.7071067811865476;
        return {D*(P.X-P.Z),P.Y,D*(P.X+P.Z)};
    };
    for (std::size_t I=Begin;I<M.Vertices.size();++I)
    {
        auto& V=M.Vertices[I];
        const auto P=Plus(Rotate(Position(M,Index(I))),{31.6,0.,60.6});
        const auto N=Rotate(Normal(M,Index(I)));
        V.Position[0]=float(P.X);V.Position[1]=float(P.Y);V.Position[2]=float(P.Z);
        V.Normal[0]=float(N.X);V.Normal[1]=float(N.Y);V.Normal[2]=float(N.Z);
    }
    using PosadkaStory::Handset::Axis;
    Shell(M,{40.58,0.,48.61},Axis::Back,2.72,3.38,.24,.83,Brass,5,.09);
    Shell(M,{40.8,0.,48.61},Axis::Back,2.31,2.96,.071,.68,Chrome,5,.024);
    Oval(M,{40.855,0.,49.54},{.052,.225,.225},EdgeDye,16,6);
    for (double S:{-1.,1.}) for (int K=0;K<2;++K)
        Oval(M,{40.88,S*(K ? .59:.28),48.34+(K ? .01:.43)},{.035,.14,.194},EdgeDye,12,5);
    Oval(M,{40.88,0.,48.02},{.042,.44,.35},EdgeDye,18,6);
}

inline void Ruff(Mesh& M)
{
    Loft(M,0.,72,5,{
        {16.5,44.8,.62,1.2,45.},{18.5,46.9,7.9,10.,45.},{22.,51.,10.7,14.8,45.},
        {26.,55.,10.6,14.,45.},{29.,58.,9.21,11.45,45.},{32.,61.,8.72,10.47,45.},
        {34.,63.,8.77,10.43,45.},{37.,65.3,8.3,9.52,45.},{40.,68.,6.1,6.8,45.},
        {42.,70.,1.8,2.51,45.}},
        [](Point P)
        {
            const double Rib=P.X-P.Z+.42*std::sin(P.Z+P.Y);
            return Mix(Mix(Straw,Ochre,Blend(-16.,-29.,Rib)),Sable,Blend(-24.,-35.,Rib));
        },{{-.7,0.,-1.},2.67,2.05});
    Collar(M);
}

inline void Brush(Mesh& M,bool End)
{
    const auto Dye=[](Point P)
    {
        const double Dark=Blend(-52.,-44.,P.X-.4*P.Z)+.87*Blend(19.,13.,P.Z);
        return Mix(Mix(Ochre,Rust,Blend(-34.,-42.,P.X)),Soot,std::min(Dark,.97));
    };
    if (!End)
        Loft(M,0.,42,5,{
            {-25.,51.,1.8,1.9,-136.},{-29.8,47.,4.3,4.2,-135.},
            {-34.1,42.3,4.8,5.2,-124.},{-37.1,35.6,4.6,5.19,-108.},
            {-39.,28.,4.1,4.6,-106.},{-39.7,25.2,2.95,3.18,-109.},
            {-40.,24.7,.62,.71,-110.}},Dye,{{-.42,0.,-1.},2.62,1.8});
    else
        Loft(M,0.,42,5,{
            {-38.1,31.,1.61,1.72,-109.},{-39.,28.,4.16,4.5,-106.},
            {-40.1,23.6,4.35,4.6,-110.},{-42.,19.4,3.73,4.04,-125.},
            {-45.,16.1,2.95,3.5,-145.},{-47.5,14.79,1.9,2.35,-162.},
            {-49.42,14.24,1.03,1.37,-173.},{-50.4,14.16,.21,.26,-175.}},
            Dye,{{-.76,0.,-.58},1.91,1.93});

}

inline Finish LegDye(Point P)
{
    const double X=P.X,Z=P.Z;
    const double Fade=Blend(28.,48.,Z+.4*std::sin(X));
    const double SaddleLine=Z+.81*(X>0. ? 21.-X:-23.-X)+.7*std::sin(X*.73+Z);
    const auto Base=Mix(Straw,Ochre,Blend(2.,25.,Z+.23*X));
    return Mix(Mix(Base,Rust,Fade*.54),Sable,Blend(33.,48.,SaddleLine));
}

inline void Paw(Mesh& M,double X,double Y)
{
    constexpr Finish Claw{0x100b08,.41f,0.f},Pad{0x090809,.77f,0.f};
    Loft(M,Y,30,3,{
        {X-2.63,3.12,.71,.97},{X-2.,3.49,2.59,2.77},{X,3.75,3.1,3.37},
        {X+1.79,3.06,3.42,2.71},{X+3.51,2.62,3.08,2.11},{X+4.3,2.12,1.62,1.54}},
        LegDye,{{1.,0.,-.68},.77,.44});
    Oval(M,{X+.3,Y,.48},{2.47,2.58,.48},Pad,24,10);
    for (int I=0;I<4;++I)
    {
        const bool Inner=I==1 || I==2;
        const double Side=(I-1.5)*1.89,Tip=X+(Inner ? 5.44:4.14);
        const double H=Inner ? 2.18:1.86;
        Oval(M,{Tip-.49,Y+Side,.41},{1.65,.89,.41},Pad,16,8);
        Loft(M,Y+Side,18,3,{
            {Tip-3.,2.33,.59,1.12},{Tip-1.04,H+.24,1.033,H},
            {Tip,H,.99,H-.23},{Tip+.92,H-.14,.81,H-.6},
            {Tip+1.37,1.55,.49,.66}},LegDye);
        Loft(M,Y+Side,12,2,{{Tip+.74,1.31,.37,.49},{Tip+1.33,1.19,.34,.42},
            {Tip+1.87,.84,.19,.27,-29.},{Tip+2.14,.48,.06,.08,-34.}},Plain(Claw));
    }
}

inline void Leg(Mesh& M,int I)
{
    const auto Axis=Motion::Joint[I];
    const double S=Axis.Y>0. ? 1.:-1.;
    const auto Segment=[&](std::initializer_list<Station> Form,double Length)
    {
        Loft(M,Axis.Y,38,4,Form,LegDye,{{-.24,0.,-1.},Length,.98});
    };
    switch (I)
    {
    case ArmL:case ArmR:
        Segment({{22.,57.9,.71,1.,-90.},{23.,54.,3.76,5.11,-90.},
            {24.48,48.,5.17,7.1,-90.},{23.29,41.8,5.05,7.32,-90.},
            {20.,35.,4.1,6.38,-90.},{17.99,30.2,3.52,4.4,-90.},
            {16.87,27.3,2.96,3.64,-90.},{16.41,26.,.75,1.24,-90.}},1.57);
        break;
    case ForeL:case ForeR:
        Segment({{16.85,32.1,1.9,2.13,-90.},{17.14,29.,3.14,4.35,-90.},
            {18.29,24.,3.13,4.03,-90.},{19.52,17.,2.68,3.11,-90.},
            {19.98,11.7,2.34,2.54,-90.},{20.01,9.42,2.39,2.75,-90.},
            {20.8,7.,2.36,2.56,-90.},{21.6,4.85,1.96,2.14,-90.}},.83);
        Oval(M,{19.4,Axis.Y-1.97*S,9.2},{1.1,.66,.75},Rust,16,8);
        break;
    case ThighL:case ThighR:
        Segment({{-23.,55.1,.82,2.,-90.},{-23.,53.,3.7,6.91,-90.},
            {-22.7,47.,5.23,9.54,-90.},{-22.1,41.,5.71,10.83,-90.},
            {-18.9,34.4,5.1,10.95,-90.},{-15.,29.5,4.03,7.52,-90.},
            {-12.7,26.4,2.63,4.91,-90.},{-12.,25.1,.71,1.36,-90.}},1.92);
        break;
    case ShinL:case ShinR:
        Segment({{-11.,30.6,1.28,1.38,-143.},{-12.8,28.8,2.94,4.18,-143.},
            {-18.2,25.6,3.69,5.54,-143.},{-24.,21.,3.39,4.56,-143.},
            {-29.4,16.5,2.41,2.69,-143.},{-31.,15.,2.24,2.59,-143.},
            {-32.16,14.2,1.64,1.93,-143.},{-32.82,13.61,.59,.68,-143.}},1.19);
        break;
    case HockL:case HockR:
        Segment({{-31.,16.9,1.36,1.54,-90.},{-31.,15.,2.29,2.55,-90.},
            {-30.87,13.,2.17,2.34,-90.},{-29.9,8.1,1.94,2.11,-90.},
            {-29.,5.17,2.26,2.45,-90.}},.74);
        break;
    default:Paw(M,Axis.X,Axis.Y);break;
    }
}
}

inline Mesh Build(int I)
{
    Mesh M;
    if (I<0 || I>=Count) return M;
    switch (I)
    {
    case Body:Anatomy::Trunk(M);break;
    case Neck:Anatomy::Ruff(M);break;
    case Head:Anatomy::Skull(M);break;
    case Jaw:Anatomy::Mandible(M);break;
    case EarL:case EarR:Anatomy::Ear(M,I==EarL ? -1.:1.);break;
    case Tail:case Plume:Anatomy::Brush(M,I==Plume);break;
    default:Anatomy::Leg(M,I);break;
    }
    const auto Pivot=Motion::Joint[I];
    for (auto& V:M.Vertices)
    {
        V.Position[0]-=float(Pivot.X);
        V.Position[1]-=float(Pivot.Y);
        V.Position[2]-=float(Pivot.Z);
    }
    return M;
}
}
