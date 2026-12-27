// Задняя панель универсала. Высоты на чертеже заданы по продольной
// оси, координата A огибает фонарь до шва четверти над задней аркой.
#pragma once
#include "P35Ten.h"
#include "P35TenBumperKits.h"
#include "P35HeatedGlass.h"

namespace PosadkaBake::Eleven
{
using Coachwork::V3;
using Coachwork::Step;
using Coachwork::FrontTrim::Finish;
using Vintage::Grid;
using TenBoot::Enamel;
using TenBoot::Joint;
using TenBoot::Gap;
using TenTail::Rubber;
constexpr Finish Felt{0x17191c,.94f,.01f},Seal{0x060608,.41f,.025f};
constexpr double Cut=Joint-Gap,Corner=Joint+Gap;
inline FVertex Detail(V3 P,Finish F)
{
    auto V=Enamel(P,0.,0.);
    Vintage::FinishVertex(V,F);
    return V;
}
inline FVertex Window(V3 P,double U,double V)
{
    return {{float(P.X),float(P.Y),float(P.Z)},{},{float(2.+U),float(V)},{1,1,1,255}};
}
inline V3 Blend(V3 A,V3 B,double T) {return {std::lerp(A.X,B.X,T),std::lerp(A.Y,B.Y,T),std::lerp(A.Z,B.Z,T)};}
inline void Move(FRefinedSection& M,std::size_t Start,double X,double Y,double Z)
{
    for (auto I=Start;I<M.Vertices.size();++I)
    {
        auto& P=M.Vertices[I].Position;
        P[0]+=float(X);
        P[1]+=float(Y);
        P[2]+=float(Z);
    }
}

// Геометрия общей кромки листа под окном. От фонаря вверх рамка
// расходится к более широкому стеклу, задние стойки завёрнуты за угол.
inline V3 Waist(double A)
{
    const double R=std::abs(A);
    if (R<=Joint)
    {
        const double T=A/Joint;
        return {-201.4+5.32*T*T,64.6*T,99.32-.58*T*T};
    }
    const double T=(R-Joint)/(TenBoot::End-Joint);
    return {-196.08+20.54*T*(.25+.75*T),std::copysign(64.6+8.81*T*(2.-T),A),98.74-3.58*T};
}

inline V3 Tail(double A,double H)
{
    const double R=std::abs(A);
    const double Ramp=std::max(0.,(61.9-H)/15.7);
    const double Height=H+9.14*Step(55.,68.,R)*Ramp;
    auto P=TenBoot::Rear(A,Height-5.5);
    P.X-=2.;
    P.Z+=5.5;
    const double Well=(1.-Step(27.5,33.8,R))*Step(46.2,47.7,H)*(1.-Step(59.25,62.,H));
    P.X=std::lerp(P.X,-203.4,Well)+1.13*(1.-Step(46.2,47.,H));
    const auto B=Waist(A);
    const double K=Step(84.,99.32,H);
    P.X=std::lerp(P.X,B.X,K);
    P.Y=std::lerp(P.Y,B.Y,K);
    P.Z=std::lerp(P.Z,B.Z+H-99.32,K);
    // На наружном радиусе полка бампера выходит вперёд раньше,
    // чем верхняя часть крыла. Подворачиваем под неё нижний пояс.
    P.Z+=.24*Step(51.,55.,R)*(1.-Step(46.2,47.7,H));
    P.Z-=1.44*Step(56.,62.,R)*(1.-Step(46.2,57.,H));
    // Точно повторяем строки вертикальной отбортовки на стыке с крылом.
    if (R>86.5)
    {
        auto W=TenBoot::Border(std::clamp(18.-(Height-56.45)*17./42.87,1.,18.));
        W.X-=2.;
        W.Y=std::copysign(W.Y,A);
        W.Z-=1.16*(1.-Step(46.2,50.,H));
        P=Blend(P,W,Step(86.5,96.,R));
    }
    return P;
}

inline void Press(FRefinedSection& Skin,FRefinedSection& Trim,int Side)
{
    constexpr double Rows[]={46.2,46.55,47.,47.43,48.,48.3,50.,53.,56.,59.,59.25,60.,60.65,61.4,
        62.,63.,66.,70.,74.,78.,81.,81.3,81.88,82.25,83.,84.,86.,88.,90.,92.,94.,96.,98.,99.32};
    constexpr int N=int(std::size(Rows))-1;
    const auto Across=[&](double U){return Side ? Side*std::lerp(Corner,96.,U) : Cut*(2.*U-1.);};
    const auto At=[&](double U,double V){return Tail(Across(U),Rows[std::lround(N*V)]);};
    const int W=Side ? 44 : 136;
    Grid(Skin,W,N,[&](double U,double V){return Enamel(At(U,V),U,V);},Side>=0);
    Grid(Skin,W,2,[&](double U,double V)
    {
        auto P=At(U,0.);
        P.X+=3.35*V;
        P.Z-=.17*std::sin(std::numbers::pi*V);
        return Enamel(P,U,V);
    },Side<0);
    // Возврат металла на вертикальных торцах, видимый из проёма.
    for (int S:{-1,1})
    {
        if (Side && S!=Side) continue;
        Grid(Skin,3,N,[&](double U,double V)
        {
            auto P=Side ? At(0.,V) : At(S<0 ? 0. : 1.,V);
            P.X+=1.84*U;
            P.Y+=(Side ? S : -S)*.18*U;
            return Enamel(P,U,V);
        },(S>0)==bool(Side));
    }
    if (!Side) return;
    Grid(Trim,3,N,[&](double U,double V)
    {
        auto P=Blend(Tail(Side*Cut,Rows[std::lround(N*V)]),At(0.,V),U);
        P.X+=.19+1.15*std::sin(std::numbers::pi*U);
        return Detail(P,Rubber);
    },Side>0);
}

inline void Wing(FRefinedSection& Trim,FRefinedSection& Light,FRefinedSection& Cover)
{
    const auto T=Trim.Vertices.size();
    Vintage::Remove(Cover,[](const FVertex& V){return V.Position[0]<-173.f;});
    const auto First=Cover.Vertices.size();
    for (int S:{-1,1}) TenTail::Unit{S,Corner,86.5,Trim}.Wing(Light,Cover);
    Move(Light,0,-2.,0.,5.5);
    Move(Cover,First,-2.,0.,5.5);
    Move(Trim,T,-2.,0.,5.5);
}

inline void Garnish(FRefinedSection& Trim,FRefinedSection& Number)
{
    const auto T=Trim.Vertices.size();
    TenTail::Unit{1,-34.12,34.12,Trim}.Panel();
    for (int S:{-1,1}) TenTail::Unit{S,34.23,Cut,Trim}.Inner();
    Move(Trim,T,-2.,0.,5.5);
    const auto B=Trim.Vertices.size();
    TenTail::Badge(Trim,-36.65,"LADA-111");
    TenTail::Badge(Trim,39.9,"15 16V");
    for (auto I=B;I<Trim.Vertices.size();++I)
    {
        auto& P=Trim.Vertices[I].Position;
        P[0]+=float(Tail(P[1],P[2]+5.5).X-TenBoot::Rear(P[1],P[2]).X);
        P[2]+=5.5f;
    }
    const auto L=Trim.Vertices.size();
    TenTail::Lock(Trim);
    Move(Trim,L,-2.7,29.,-10.75);
    const auto Rim=Trim.Vertices.size(),Plate=Number.Vertices.size();
    TenBumpers::Bumper{false}.Mount(Trim,&Number);
    Move(Trim,Rim,2.85,0.,14.5);
    Move(Number,Plate,2.85,0.,14.5);
}

inline V3 PanePoint(double T,double V)
{
    const double B=T*T;
    return {std::lerp(-171.2+3.31*B,-201.55+5.31*B,V)-3.75*V*(1.-V),
            T*(51.45+12.45*V),std::lerp(137.65-2.57*B,99.50-.58*B,V)};
}
inline void Screen(FRefinedSection& Glass,FRefinedSection& Trim)
{
    HeatedGlass::Sheet Pane;
    Pane.Surface=[](double U,double V){return PanePoint(1.-2.*U,V);};
    Grid(Glass,60,30,[&](double U,double V){return Window(Pane.Sample(U,V),U,V);},true);
    Pane.Dress(Trim,true,2002);
    // Резиновая перемычка между нижними углами стекла и подгибом двери.
    Grid(Trim,60,4,[&](double U,double V)
    {
        return Pane.At(std::lerp(-.02,1.02,U),.983+.071*V,-.68-1.03*V,Seal);
    },true);
}

// Козырёк двери. Третий стоп-сигнал движется вместе с ней.
inline void Visor(FRefinedSection& Skin,FRefinedSection& Trim,FRefinedSection& Light)
{
    auto At=[](double Y,double X,double Z)
    {
        const double B=Y*Y/2704.;
        return V3{-170.+3.4*B+X*(1.-.89*B),Y,140.30-2.65*B+Z};
    };
    struct Rib {double X,Z;};
    constexpr Rib Path[]={{3.,-.2},{0.,0.},{-4.1,-.22},{-5.86,-.62},{-6.,-1.13},
        {-5.68,-2.88},{-5.31,-3.23},{-4.27,-3.42},{2.,-3.29}};
    Grid(Skin,64,8,[&](double U,double V)
    {
        const auto R=Path[std::lround(8*V)];
        return Enamel(At((2.*U-1.)*52.,R.X,R.Z),U,V);
    });
    for (int S:{-1,1})
        Grid(Skin,8,1,[&](double U,double V)
        {
            const auto R=Path[std::lround(8*U)];
            return Enamel(At(52.*S,std::lerp(R.X,2.8,V),R.Z),U,V);
        },S>0);
    for (bool Lens:{false,true})
        Grid(Lens ? Light : Trim,48,4,[&](double U,double V)
        {
            const double D=V-.5;
            const auto P=At((Lens ? 12.1 : 12.55)*(2.*U-1.),Lens ? -6.40+.35*D*D : -6.16,
                -1.98+(Lens ? 1.63 : 2.12)*D);
            return Detail(P,Lens ? TenTail::Red : Rubber);
        },true);
}
}
