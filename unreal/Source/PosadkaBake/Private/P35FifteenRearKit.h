// Сменные задние бамперы 2115. Ниша под номер, её рамка и плафоны
// остаются штатными. За выпуск и его крепление отвечает панель 0.
#pragma once
#include "P35FifteenBumper.h"

namespace PosadkaBake::FifteenRearKit
{
using namespace FifteenBumper;
constexpr Finish Rubber{0x050607,.61f,.03f},Graphite{0x101215,.48f,.13f},
    Lip{0x23272a,.36f,.39f},Dark{0x020304,.72f,.03f},Steel{0x949c9e,.23f,.73f};

struct Apron
{
    bool Sprint;
    static constexpr int Bottom=int(std::size(Contour))-1;
    static constexpr int Shield=26,Inlet=38,Outlet=54;

    FVertex Surface(int I,int J) const
    {
        auto P=At(I,J,false);
        const int K=std::abs(I);
        if (J<=28 || K>=Wall-2) return P;
        const double Y=P.Position[1],A=std::abs(Y);
        const double Blend=1.-Step(Corner-1,Wall-2,K);
        const double CornerAngle=std::clamp((K-Face)/26.,0.,1.)*std::numbers::pi*.5;
        // Середину опускаем лишь ниже ниши. Подъём вокруг наконечника
        // идёт и по внутренней полке, чтобы труба не задела её на скосе.
        const double Low=Step(35.-6.*Step(27.5,37.,A),43.,J);
        const double Gap=std::abs(Y+42.);
        const double Drop=std::lerp(-1.27+.092*Gap*Gap,Sprint ? 5.78 : 2.36,Step(3.2,8.,Gap));
        P.Position[2]-=float(Blend*Drop*Low);
        double Inset=-(Sprint ? 1.26 : .68)*Low*(1.-Step(Face,Corner,K));
        if (Sprint)
        {
            const double Well=1.-Step(26.8,33.5,A+2.9*(1.-Low));
            Inset+=Well*Step(35.,44.,J)*5.07;
            // Две рельефные поперечины в нише на каждом скруглении.
            const double Duct=Step(Inlet-1,Inlet+2,K)*(1.-Step(Outlet-2,Outlet+1,K));
            const double Blade=Step(30.,32.,J)*(1.-Step(32.,34.,J))+
                               Step(34.,36.,J)*(1.-Step(36.,38.,J));
            Inset+=Duct*(2.21*Step(28.,31.,J)*(1.-Step(38.,42.,J))-1.43*Blade);
        }
        P.Position[0]+=float(Blend*Inset*std::cos(CornerAngle));
        P.Position[1]-=float((I<0 ? -1. : 1.)*Blend*Inset*std::sin(CornerAngle));
        return P;
    }

    // Вставки с фаской на наклонном поясе между нишей номера и углом.
    // Призмы собраны в общей сетке с красной линзой и уплотнителем.
    static void Reflector(FRefinedSection& M,int Side)
    {
        constexpr Finish Wine{0x480106,.22f,.13f},Red{0xad0407,.185f,.09f},Hot{0xee1a14,.16f,.15f};
        struct Bead {double Width,Rise; Finish F;};
        constexpr Bead Rim[]={{.62,-.47,Rubber},{.58,.18,Rubber},{.49,.28,Steel},
            {.4,.29,Lip},{.31,.26,Wine},{.24,.438,Wine},{.1,.54,Red},{0.,.56,Red}};
        constexpr int N=int(std::size(Rim))-1,W=2*N+44,H=2*N+8;
        Grid(M,W,H,[&](double U,double V)
        {
            const int I=int(std::lround(U*W)),J=int(std::lround(V*H));
            const int A=std::min(I,W-I),B=std::min(J,H-J);
            const auto R=Rim[std::min({N,A,B})];
            const double T=A<N ? (I<N ? -1. : 1.)*(7.92+Rim[A].Width) : (I-.5*W)*.36;
            const double H0=B<N ? (J<N ? 1. : -1.)*(1.07+Rim[B].Width) : (.5*H-J)*.2675;
            const double Y=52.+T*(1.-.077*std::pow(H0/1.69,4.));
            const double Z=44.31+.044*T+H0*(1.-.28*Step(3.,8.6,std::abs(T)));
            const double X=-218.+5.75*Y*Y/4096.+.31-.126*(Z-44.31);
            const bool Prism=A>N && B>N && (I+J)%2;
            return Vertex(X-R.Rise-(Prism ? .068 : 0.),Side*Y,Z,Prism ? Hot : R.F);
        },Side<0);
    }

    void Vane(FRefinedSection& M,int I) const
    {
        struct Section {double Offset,Scale;};
        constexpr Section Bevel[]={{-.58,0.},{-.49,.15},{-.345,.92},{-.26,.99},{-.18,1.},
            {.18,1.},{.26,.99},{.345,.92},{.49,.15},{.58,0.}};
        constexpr int Start=35;
        Grid(M,9,Bottom-Start,[&](double U,double V)
        {
            const auto B=Bevel[std::lround(9.*U)];
            const int J=Start+int(std::lround((Bottom-Start)*V));
            const auto [X,Y,Z]=Vintage::Point(Surface(I,J));
            const double Angle=Step(41.,47.,J)*std::numbers::pi*.5;
            const double D=B.Scale*Step(Start,42.,J)*(1.-Step(46.,Bottom,J))-.19;
            return Vertex(X+.00281*Y*B.Offset-3.45*D*std::cos(Angle),Y+B.Offset,
                          Z-1.57*D*std::sin(Angle),B.Scale>.97 ? Lip : Graphite);
        });
    }

    enum class Layer { Paint,Seam,Hem,Diffuser,Vent };
    void Build(FRefinedSection& Paint,FRefinedSection& Trim) const
    {
        const auto SurfaceBand=[&](int L,int R,int T,int B,Layer Type)
        {
            Grid(Type==Layer::Paint ? Paint : Trim,R-L,B-T,[&](double U,double V)
            {
                const int I=L+int(std::lround((R-L)*U)),J=T+int(std::lround((B-T)*V));
                auto P=Surface(I,J);
                if (Type!=Layer::Paint)
                {
                    Finish F=Graphite;
                    if (Type==Layer::Seam) F=J==12 ? (Sprint ? Lip : Steel) : Rubber;
                    if (Type==Layer::Hem) F=J==45 ? Lip : Rubber;
                    if (Type==Layer::Diffuser && (J<38 || std::abs(I)>Shield-2)) F=Rubber;
                    if (Type==Layer::Vent) F=J==32 || J==36 ? Lip : J==33 || J==37 ? Graphite : Dark;
                    Vintage::FinishVertex(P,F);
                }
                return P;
            });
        };
        SurfaceBand(-End,End,0,11,Layer::Paint);
        SurfaceBand(-End,End,11,13,Layer::Seam);
        if (!Sprint)
        {
            SurfaceBand(-End,End,13,45,Layer::Paint);
            SurfaceBand(-End,End,45,Bottom,Layer::Hem);
            for (int S:{-1,1}) Reflector(Trim,S);
            return;
        }
        SurfaceBand(-End,End,13,28,Layer::Paint);
        SurfaceBand(-Shield,Shield,28,35,Layer::Paint);
        SurfaceBand(-Shield,Shield,35,Bottom,Layer::Diffuser);
        for (int S:{-1,1})
        {
            const auto Band=[&](int L,int R,int T,int B,Layer F)
            {SurfaceBand(S<0 ? -R : L,S<0 ? -L : R,T,B,F);};
            Band(Shield,Inlet,28,44,Layer::Paint);
            Band(Inlet,Outlet,28,41,Layer::Vent);
            Band(Inlet,Outlet,41,44,Layer::Paint);
            Band(Outlet,End,28,44,Layer::Paint);
            Band(Shield,End,44,Bottom,Layer::Hem);
            for (int K:{2,5,8}) Vane(Trim,S*K);
        }
    }
};

inline bool Apply(int Style,FRefinedSection& Paint,FRefinedSection& Trim)
{
    if (Style<1 || Style>2) return false;
    // Удаляем широкий серый пояс и его окантовку. Внутри ниши чёрная
    // кромка проходит по дну кармана, а не по рамке номера или плафонам.
    Vintage::Remove(Trim,[](const FVertex& V)
    {
        using Coachwork::FrontTrim::Match;
        if (Match(V,.57,.04) || Match(V,.47,.055)) return true;
        const auto [X,Y,Z]=Vintage::Point(V);
        return Match(V,.66,.015) && (std::abs(Y)>27.28 || Z>48. || std::abs(X+212.11)<.001);
    });
    Paint={};
    Apron{Style==2}.Build(Paint,Trim);
    TorpBody::FinishFaces(Paint);
    TorpBody::FinishFaces(Trim);
    return true;
}
}
