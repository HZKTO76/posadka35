// Капот и крышка багажника 11183. Параметр U идёт от продольной оси
// к крылу, V от наружного торца к основанию стекла.
#pragma once
#include "P35KalinaCabin.h"

namespace PosadkaBake::KalinaPanels
{
using namespace KalinaShape;

inline V3 Grille(double A,double V)
{
    const auto B=Lamp(1,0.,V);
    return {B.X+3.29*(1.-A*A),B.Y*A,B.Z+.49*(1.-A*A)};
}

inline V3 Tail(int S,double U,double V)
{
    const double R=1.-U;
    const double Top=96.6-1.35*U-9.91*U*U;
    return {-194.6+17.28*U*(.34+.66*U)+V*(2.08+1.23*U),
        S*(56.84+22.59*U*(1.82-.82*U)+V*(3.33*R-1.21*U)),
        std::lerp(60.4+3.94*U,Top,V)};
}
inline V3 Nose(double A)
{
    const auto P=A<.56 ? Grille(A/.56,1.) : Lamp(1,(A-.56)/.44,1.);
    return {P.X-.14,P.Y,P.Z+.24};
}
inline V3 Cowl(double T)
{
    auto P=ScreenPoint(true,T,1.);
    P.X+=4.07-1.9*T*T;
    P.Z-=1.15;
    return P;
}
inline V3 Hood(double A,double V)
{
    const double T=std::abs(A);
    auto P=Mix(Nose(T),Cowl(T),V);
    P.Y=std::copysign(P.Y,A);
    const double Bulge=(1.-V)*std::pow(V,.63);
    P.Z+=(18.1-7.56*T*T)*Bulge+1.46*Step(.45,.74,T)*(1.-Step(.74,.84,T))*std::sin(V*std::numbers::pi);
    P.X+=(1.-V)*V*(4.8+2.65*T*T);
    return P;
}

inline V3 Boot(double T,double V)
{
    const auto P=Tail(1,0.,V);
    const double Q=1.-T*T;
    const double H=P.Z;
    const double Well=(1.-Step(26.,32.,std::abs(T*P.Y)))*Step(64.,68.,H)*(1.-Step(79.,82.32,H));
    return {std::lerp(P.X-4.96*Q,-194.17+.37*T*T,Well),
        T*(P.Y-.27),H+.57*Q};
}
inline V3 Ledge(double T,double V)
{
    const auto P=Boot(T,1.);
    const auto Q=ScreenPoint(false,T,1.);
    auto B=Mix(P,Q,V);
    B.X-=2.41*(1.-V)*V+.52*V*V;
    B.Z+=(8.65-1.83*T*T)*std::pow(V,.48)*(1.-V);
    return B;
}

inline void HoodSheet(FRefinedSection& Skin,FRefinedSection& Trim)
{
    Grid(Skin,100,40,[](double U,double V){return Paint(Hood(2.*U-1.,V),U,V);});
    Grid(Trim,48,20,[](double U,double V)
    {
        auto P=Hood((2.*U-1.)*.96,.014+.97*V);
        P.Z-=1.65;
        return Metal(P,Felt);
    },true);
    for (int S:{-1,1})
    {
        Grid(Skin,40,4,[&](double U,double V)
        {
            auto P=Hood(S,U);
            P.Y-=S*1.23*V;
            P.Z-=1.75*V;
            return Paint(P,U,V);
        },S>0);
        Bead(Trim,40,[&](double U){auto P=Hood(S,U);P.Y+=.16*S;P.Z-=.16;return P;},.21,Seal);
        auto P=Hood(.44*S,.848);
        Box(Trim,P,{1.,.72,.43},Satin,.65);
    }
    Grid(Skin,100,3,[](double U,double V)
    {
        auto P=Hood(2.*U-1.,0.);
        P.Z-=.82*V; P.X-=1.27*V;
        return Paint(P,U,V);
    },true);
}

inline void GlassBase(FRefinedSection& Trim)
{
    Grid(Trim,60,9,[](double U,double V)
    {
        const double T=U*2.-1.;
        auto P=Mix(ScreenPoint(true,T,1.),Cowl(T),V);
        P.Z-=.3*std::sin(V*std::numbers::pi);
        return Metal(P,Rubber);
    },true);
    for (int I=-38;I<=38;++I)
    {
        const double T=I/42.;
        const auto P=Mix(ScreenPoint(true,T,1.),Cowl(T),.49);
        Box(Trim,{P.X,P.Y,P.Z-.27},{.89,.31,.14},Seal);
    }
}

inline void Lid(FRefinedSection& Skin,FRefinedSection& Trim)
{
    Grid(Skin,88,40,[](double U,double V){return Paint(Boot(2.*U-1.,V),U,V);},true);
    Grid(Skin,88,32,[](double U,double V){return Paint(Ledge(2.*U-1.,V),U,V);},true);
    for (int S:{-1,1})
    {
        Bead(Trim,32,[&](double U){return Ledge(S,U);},.21,Seal);
        Bead(Trim,40,[&](double U){return Boot(S,U);},.22,Seal);
        Grid(Skin,32,3,[&](double U,double V)
        {
            auto P=Ledge(S,U);P.Z-=1.98*V;P.Y-=S*1.86*V;
            return Paint(P,U,V);
        },S<0);
    }
    Grid(Trim,36,24,[](double U,double V)
    {
        auto P=Boot((2.*U-1.)*.965,.01+.97*V);
        P.X+=2.4;
        return Metal(P,Felt);
    });
    Grid(Trim,36,18,[](double U,double V)
    {
        auto P=Ledge((2.*U-1.)*.965,.003+.96*V);
        P.Z-=1.76;
        return Metal(P,Felt);
    });
    Bead(Trim,88,[](double U){return Ledge(2.*U-1.,1.);},.27,Seal);
    Bead(Trim,88,[](double U){return Boot(2.*U-1.,0.);},.206,Rubber);
}

inline double End(bool NoseSide) {return NoseSide ? Front+Radius : Rear-Radius;}
inline V3 Shoulder(int S,bool NoseSide,double U)
{
    const double X=std::lerp(Foot(NoseSide ? 0 : 2),End(NoseSide),U);
    auto P=Side(S,X,Belt(X));
    if (NoseSide)
    {
        P.Z-=10.6*U*U;
        P.Y+=S*2.28*U;
    }
    else
    {
        const double T=Step(133.1,-End(false),-X);
        P.Z-=4.26*T;
        P.Y+=S*1.48*T;
    }
    return P;
}
inline V3 WingEnd(int S,bool NoseSide,double Z)
{
    const auto R=Shoulder(S,NoseSide,1.);
    const double V=(Z-Hub)/(R.Z-Hub);
    return Side(S,R.X,Z,V*V*(std::abs(R.Y)-Width(R.X,R.Z)));
}
inline V3 Corner(int S,bool FrontSide,double U)
{
    const auto A=FrontSide ? Lamp(S,1.,0.) : Tail(S,1.,0.);
    const auto B=WingEnd(S,FrontSide,FrontSide ? 60.52 : 64.76);
    auto P=Mix(A,B,U);
    P.Y+=S*(FrontSide ? 1.38 : .64)*std::sin(std::numbers::pi*U);
    return P;
}

inline void WheelWell(int S,bool NoseSide,FRefinedSection& Skin,FRefinedSection& Trim)
{
    const double X=NoseSide ? Front : Rear;
    const auto Arc=[&](double U,double V)
    {
        const double A=std::numbers::pi*U;
        auto P=Side(S,X+Radius*std::cos(A),Hub+Radius*std::sin(A));
        P.Y-=V*S;
        return P;
    };
    Grid(Skin,80,4,[&](double U,double V)
    {
        return Paint(Arc(U,1.52*V),U,V);
    },S>0);
    Grid(Trim,80,10,[&](double U,double V)
    {
        auto P=Arc(U,1.48+27.*V);
        P.Z+=1.12*V;
        return Metal(P,Rubber);
    },S>0);
    // Закрываем просвет за колесом между подкрылком и щитом моторного отсека.
    Grid(Trim,64,12,[&](double U,double V)
    {
        const auto P=Arc(U,27.9);
        return Metal({P.X,P.Y,17.9+V*(P.Z-17.9)},Rubber);
    },S<0);
}

inline void Wing(int S,bool NoseSide,FRefinedSection& Skin,FRefinedSection& Trim)
{
    const int Index=NoseSide ? 0 : 2,Sign=NoseSide ? 1 : -1;
    const double Outside=End(NoseSide),Inside=(NoseSide ? Front : Rear)-Sign*Radius;
    const auto Base=[&](double U)
    {
        if (U<.125) return std::lerp(Cut(Index,Hub),Inside,U*8.);
        return std::lerp(Inside,Outside,.5-.5*std::cos(std::numbers::pi*(U-.125)/.875));
    };
    const auto Strip=[&](double U,double V)
    {
        const auto R=Shoulder(S,NoseSide,U);
        const double A=Base(U);
        const double H=std::lerp(Arch(A),R.Z,V);
        double X=std::lerp(A,R.X,V);
        if (U<.125)
        {
            const double B=std::lerp(Cut(Index,Hub),Foot(Index),V);
            X+=(Cut(Index,H)-B)*(1.-8.*U);
        }
        auto P=Side(S,X,H);
        P.Y+=S*V*V*(std::abs(R.Y)-Width(R.X,R.Z));
        return P;
    };
    const auto BaseIndex=Skin.Vertices.size();
    Grid(Skin,96,32,[&](double U,double V){return Paint(Strip(U,V),U,V);},S==Sign);
    WheelWell(S,NoseSide,Skin,Trim);
    // Горизонтальная часть крыла примыкает к капоту или к задней полке.
    const auto Top=[&](double U)
    {
        auto P=NoseSide ? Hood(S,1.-U) : Ledge(S,1.-U);
        P.Y+=S*.29*Step(0.,.08,U);
        return P;
    };
    const auto Ridge=[&](double V,double T)
    {
        auto P=Mix(Shoulder(S,NoseSide,1.),NoseSide ? Top(1.) : Tail(S,T,1.),V);
        P.Y+=S*std::sin(std::numbers::pi*V)*(NoseSide ? 1.7 : 2.64);
        P.Z+=std::sin(std::numbers::pi*V)*1.19;
        return P;
    };
    Grid(Skin,60,16,[&](double U,double V)
    {
        auto A=Shoulder(S,NoseSide,U);
        if (!NoseSide)
        {
            const double X=std::lerp(Post(S,3,0.).X,Outside,U);
            A=Shoulder(S,false,(X-Foot(2))/(Outside-Foot(2)));
        }
        auto P=Mix(A,Top(U),V);
        P.Y+=S*std::sin(std::numbers::pi*V)*U*(NoseSide ? 1.7 : 2.64);
        P.Z+=std::sin(std::numbers::pi*V)*U*1.19;
        return Paint(P,U,V);
    },S==Sign);
    if (NoseSide)
        Grid(Skin,16,5,[&](double U,double V)
        {
            const auto P=Mix(Post(S,0,0.),Mix(ScreenPoint(true,S,1.),Cowl(S),V),.0001+.9999*U);
            return Paint(P,U,V);
        },S<0);
    else
        Grid(Skin,36,24,[&](double U,double V)
        {
            return Paint(Ridge(.0001+.9999*V,U),U,V);
        },S<0);
    // У фонаря четыре границы известны. Линейная интерполяция между
    // соседними сечениями с поправкой на дуги верхней и нижней кромок.
    Grid(Skin,32,32,[&](double U,double V)
    {
        const auto F=NoseSide ? Lamp(S,1.,V) : Tail(S,1.,V);
        const auto J=Corner(S,NoseSide,1.);
        const auto E=Shoulder(S,NoseSide,1.);
        // Боковая грань совпадает с сеткой крыла, включая закругление
        // пояса. Хорда между концами здесь оставляла вертикальный просвет.
        const double T=32.*(std::lerp(J.Z,E.Z,V)-Hub)/(E.Z-Hub);
        const double R=std::min(31.,std::floor(T));
        const auto Edge=Mix(Strip(1.,R/32.),Strip(1.,(R+1.)/32.),T-R);
        auto P=Mix(F,Edge,U);
        const auto Low=Corner(S,NoseSide,U);
        const auto High=Ridge(1.-U,1.);
        const auto Diff=Mix(Low,High,V)-Mix(Mix(NoseSide ? Lamp(S,1.,0.) : Tail(S,1.,0.),J,U),Mix(Ridge(1.,1.),E,U),V);
        P.X+=Diff.X;P.Y+=Diff.Y;P.Z+=Diff.Z;
        return Paint(P,U,V);
    },S!=Sign);
    // В зоне сопряжения штамповки обе продольные поверхности крыла
    // должны иметь одну касательную у торца арки, без вертикальной полосы.
    for (auto I=BaseIndex;I<Skin.Vertices.size();++I)
    {
        auto& Vertex=Skin.Vertices[I];
        const auto [X,Y,Z]=Vintage::Point(Vertex);
        const double Edge=1.-Step(0.,NoseSide ? 12. : 17.,std::abs(X-Outside));
        const double C=Step(NoseSide ? 51. : 57.,NoseSide ? 62. : 67.,Z)*
                       (1.-Step(NoseSide ? 70. : 89.,NoseSide ? 77. : 97.,Z));
        const double W=Edge*C*Step(72.,76.,std::abs(Y));
        if (!W && (NoseSide || X>=-133.1 || Z<78.)) continue;
        auto N=Mix({Vertex.Normal[0],Vertex.Normal[1],Vertex.Normal[2]},
                         {Sign*.082,double(S),.081},W);
        // Общее скругление верхнего плеча над фонарём.
        if (!NoseSide)
        {
            const double T=Step(135.,159.,-X)*Step(78.,92.,Z);
            const double L=Step(70.,80.,std::abs(Y));
            const V3 Normal{-.18-.43*Step(172.,195.,-X),S*(.19+.82*L),1.-.88*L};
            N=Mix(N,Normal,.87*T);
        }
        const double D=std::sqrt(N.Dot(N));
        Vertex.Normal[0]=float(N.X/D); Vertex.Normal[1]=float(N.Y/D); Vertex.Normal[2]=float(N.Z/D);
    }
    if (NoseSide)
    {
        const FactoryDetails::Patch Patch(Skin,S,105.6,73.1);
        FactoryDetails::Detail Flasher{Trim,Patch,S,105.6,73.1};
        Flasher.Repeater(false);
    }
}
}
