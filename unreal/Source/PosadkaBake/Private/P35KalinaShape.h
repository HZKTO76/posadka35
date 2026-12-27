// Размеры ВАЗ-11183 в сантиметрах UE. X направлен вперёд.
// Арки, металл крыльев и торцы бамперов используют общие сечения.
#pragma once
#include "P35Vintage.h"

namespace PosadkaBake::KalinaShape
{
using Coachwork::V3;
using Coachwork::Step;
using Coachwork::FrontTrim::Finish;
using Vintage::Grid;

constexpr double Front=128.,Rear=-119.,Radius=35.85,Hub=28.08;
constexpr double Inner=36.85,Tip=67.18,Outer=73.64;

inline V3 Lamp(int S,double U,double V)
{
    const double T=1.-U;
    const double Y=std::lerp(Inner,Outer,U)-V*V*(6.46*std::pow(U,5.)-2.45*std::pow(T,8.));
    const double Z=std::lerp(56.15+3.37*U*U,65.36+11.45*U-1.75*U*U,V);
    const double X=194.58-8.58*U-8.94*U*U-V*(1.55+2.64*U)+.88*V*(1.-V);
    return {X,S*Y,Z};
}
}

namespace PosadkaBake::KalinaShape
{
constexpr Finish Seal{0x030405,.57f,.03f},Satin{0x090a0c,.36f,.14f},
    Rubber{0x08090b,.68f,.01f},Nickel{0x999da2,.24f,.88f},
    Mirror{0x818b97,.075f,.91f},Felt{0x15161a,.87f,.01f},
    Pearl{0xb8bcc2,.16f,.48f},Amber{0xf79416,.23f,.09f},
    Red{0xb10409,.185f,.12f},Claret{0x4d0104,.29f,.03f};

inline V3 Mix(V3 A,V3 B,double T)
{
    return {std::lerp(A.X,B.X,T),std::lerp(A.Y,B.Y,T),std::lerp(A.Z,B.Z,T)};
}
inline FVertex Paint(V3 P,double U,double V)
{
    return {{float(P.X),float(P.Y),float(P.Z)},{},{float(U),float(V)},{255,255,255,255}};
}
inline FVertex Metal(V3 P,Finish F)
{
    auto V=Paint(P,0.,0.);
    Vintage::FinishVertex(V,F);
    return V;
}
inline FVertex Window(V3 P,double U,double V)
{
    return {{float(P.X),float(P.Y),float(P.Z)},{},{float(2.+U),float(V)},{1,1,1,255}};
}
inline double Power(double A,double N) {return std::copysign(std::pow(std::abs(A),N),A);}
inline double Arch(double X)
{
    const double D=X-(X>=0. ? Front : Rear);
    return std::sqrt(std::max(0.,Radius*Radius-D*D))+Hub;
}
inline double Belt(double X) {return 94.1-.043*X;}
inline double Width(double X,double Z)
{
    const double D=std::abs(X-(X>=0. ? Front : Rear));
    const double R=std::hypot(D,std::max(0.,Z-Hub));
    const double K=1.-Step(Front+4.,Front+56.,std::abs(X));
    const double Q=Belt(X)-Z;
    const double ArchRim=(1.-Step(Radius+1.8,Radius+11.8,R))*Step(18.,27.,Z);
    const double Waist=Step(0.,24.,Q);
    const double Low=Step(19.,58.,Z);
    const double Band=Z-(52.-.041*X);
    const double Highlight=.26*std::exp(-Band*Band*.42)*(1.-Step(Front-43.,Front-25.,std::abs(X)));
    const double W=77.66+3.22*Waist-4.04*(1.-Low)-1.86*(1.-K)+Highlight;
    return std::lerp(W,83.8-1.14*(1.-K)-.34*Step(Radius,Radius+1.8,R),ArchRim);
}
inline V3 Side(int S,double X,double Z,double Extra=0.) {return {X,S*(Width(X,Z)+Extra),Z};}
inline double FrontCut(double Z) {return 82.+2.4*std::pow((Z-55.)/36.,2.);}
inline double MiddleCut(double Z) {return -17.4+.98*std::pow((Z-52.)/36.,2.);}
inline double RearCut(double Z) {return -75.2-34.7*Step(28.,84.,Z)+.72*Step(88.,99.,Z);}
inline double Cut(int I,double Z) {return I==0 ? FrontCut(Z) : I==1 ? MiddleCut(Z) : RearCut(Z);}
inline double Foot(int I)
{
    double X=Cut(I,95.);
    for (int K=0;K<6;++K) X=Cut(I,Belt(X));
    return X;
}

// Формуем выпуклые накладки с плавной кромкой. Используем для
// окрашенных корпусов, вкладышей из ABS, ручек и малых креплений.
template<class Vertex>
inline void Form(FRefinedSection& M,int N,V3 C,V3 R,double E,Vertex At)
{
    Grid(M,N,16,[&](double U,double V)
    {
        const double A=U*2.*std::numbers::pi,B=(V-.5)*std::numbers::pi;
        const double W=std::max(.004,Power(std::cos(B),E));
        return At(V3{C.X+R.X*Power(std::cos(A),E)*W,C.Y+R.Y*Power(std::sin(A),E)*W,
                     C.Z+R.Z*Power(std::sin(B),E)},U,V);
    });
}
inline void Box(FRefinedSection& M,V3 P,V3 R,Finish F,double E=.43)
{
    Form(M,28,P,R,E,[&](V3 Q,double,double){return Metal(Q,F);});
}
template<class Path>
inline void Bead(FRefinedSection& M,int N,Path At,double RadiusCM,Finish F)
{
    Grid(M,N,8,[&](double U,double V)
    {
        const auto A=At(U),D=At(std::min(1.,U+.0001))-At(std::max(0.,U-.0001));
        const auto Unit=[](V3 B){const double L=std::max(1.e-10,std::sqrt(B.Dot(B)));return V3{B.X/L,B.Y/L,B.Z/L};};
        const V3 T=Unit(D);
        const auto B=Unit(T.Cross(std::abs(T.Y)>.94 ? V3{0.,0.,1.} : V3{0.,1.,0.})),C=B.Cross(T);
        const double P=2.*std::numbers::pi*V,X=RadiusCM*std::cos(P),Y=RadiusCM*std::sin(P);
        return Metal({A.X+B.X*X+C.X*Y,A.Y+B.Y*X+C.Y*Y,A.Z+B.Z*X+C.Z*Y},F);
    });
}
inline V3 ScreenPoint(bool Nose,double T,double V)
{
    const double F=T*T;
    const double X=Nose ? std::lerp(33.2-6.*F,104.3-13.2*F,V) : std::lerp(-101.+5.*F,-155.2+9.4*F,V);
    const double Z=Nose ? std::lerp(146.55-2.8*F,100.25-3.61*F,V) : std::lerp(146.-2.84*F,109.54-2.11*F,V);
    return {X,T*std::lerp(54.5,Nose ? 70.7 : 67.74,V),Z+3.35*V*(1.-V)};
}
inline V3 RoofPoint(double R,double V)
{
    const auto P=Mix(ScreenPoint(true,R,0.),ScreenPoint(false,R,0.),V);
    return {P.X,P.Y,P.Z+(3.733-1.23*R*R)*4.*V*(1.-V)};
}
inline V3 RoofEdge(int S,double X)
{
    const auto P=RoofPoint(S,(27.2-X)/123.2);
    return {X,S*58.42,P.Z-.98};
}
inline V3 Post(int S,int I,double T)
{
    constexpr double Top[]={27.2,-25.,-84.7,-96.};
    const double X=I==3 ? -133.1 : Foot(I);
    auto P=Mix(Side(S,X,Belt(X)),RoofEdge(S,Top[I]),T);
    P.Y+=S*2.67*T*(1.-T);
    P.X+=(I==0 ? 3.4 : I==1 ? .7 : I==2 ? -6.64 : -12.3)*T*(1.-T);
    return P;
}
}
