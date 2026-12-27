// ВАЗ-2108, 2109 и 21099. Отдельный подвижный руль, сантиметры UE.
// Система координат saray_steering. X вдоль колонки, Y вправо, Z вверх
// в плоскости обода. В конце переводим всё в координаты мастер-кузова.
#pragma once
#include "P35Niva.h"
#include "../../Posadka35/PosadkaCabin.h"

namespace PosadkaBake::SamaraWheel
{
using Niva::Vec;
using Niva::Right;
using Niva::Forward;
using Niva::Up;
using Niva::Surface;
using Niva::Pi;

inline constexpr double Angle=.42,Radius=18.2;
inline constexpr Surface Vinyl{1,0x121519,.61f,.025f},Grain{1,0x1d2124,.68f,.024f},
    Rubber{1,0x0c0e10,.55f,.037f},Seam{1,0x050608,.78f,.015f},
    Satin{1,0x222629,.43f,.065f},Lever{1,0x111315,.52f,.05f},
    Edge{1,0x363a3d,.39f,.15f},Plate{1,0x07080a,.35f,.14f},
    Script{1,0xb7b9b0,.33f,.36f},Steel{1,0x484b4c,.31f,.73f};

inline Vec Tilt(Vec P)
{
    const double C=std::cos(Angle),S=std::sin(Angle);
    return {P.X*C-P.Z*S,P.Y,P.X*S+P.Z*C};
}

struct Wheel
{
    Niva::Car G{false,0};

    // Резиновый обод с мягкими подпальцевыми углублениями на обороте.
    // Кантик пресс-формы и стыки сегментов проходят по самой оболочке.
    void Hoop()
    {
        G.Grid(Vinyl,192,32,Right,[](double U,double V)
        {
            const double A=2.*Pi*U,B=2.*Pi*V;
            const double D=std::sin(B),R=std::cos(B);
            const double Scallop=Niva::Smooth(.14,.92,D)*(.5+.5*std::cos(32.*A));
            const double Grip=.5+.5*std::cos(2.*A);
            const double Width=1.518+.041*Grip-.027*Scallop;
            return Vec{(1.525+.046*Grip-.093*Scallop)*D,
                (Radius+Width*R)*std::cos(A),(Radius+Width*R)*std::sin(A)};
        });
        for (double K:{0.,Pi})
            G.Grid(Seam,160,4,Right*std::cos(K),[&](double U,double V)
            {
                const double A=2.*Pi*U,B=K+.057*(V-.5);
                const double W=1.518+.041*std::pow(std::cos(A),2)+.019*std::sin(Pi*V)-.002;
                return Vec{W*std::sin(B),(Radius+W*std::cos(B))*std::cos(A),
                            (Radius+W*std::cos(B))*std::sin(A)};
            });
        for (int S:{-1,1}) for (double Z:{-.675,.255})
        {
            const double A=S<0 ? Pi-Z : Z;
            G.Grid(Rubber,32,5,{0.,std::cos(A),std::sin(A)},[&](double U,double V)
            {
                const double T=A+.008*(V-.5),B=2.*Pi*U;
                const double Grip=std::pow(std::cos(T),2);
                const double D=std::sin(B),Scallop=Niva::Smooth(.14,.92,D)*(.5+.5*std::cos(32.*T));
                const double Rim=.028*std::sin(Pi*V)-.004;
                const double R=Radius+(1.518+.041*Grip-.027*Scallop+Rim)*std::cos(B);
                return Vec{(1.525+.046*Grip-.093*Scallop+Rim)*D,R*std::cos(T),R*std::sin(T)};
            });
        }
    }

    // Скруглённые прямоугольные сечения. Профиль идёт от тыльной
    // посадочной плоскости к лицевой с отдельными нормалями каждой фаски.
    struct Rib {double Depth,W,H;Surface Finish;};
    void Pad(double Y,double Z,double Power,std::initializer_list<Rib> Levels,double Bow=0.)
    {
        const int Segments=Power>2. ? 64 : 40;
        const auto At=[&](double U,double D,double W,double H)
        {
            const double C=std::cos(2.*Pi*U),S=std::sin(2.*Pi*U);
            const double Scale=std::pow(std::pow(std::abs(C),Power)+std::pow(std::abs(S),Power),-1./Power);
            const double Side=C*W*Scale;
            return Vec{D+Bow*Side*Side,Y+Side,Z+S*H*Scale};
        };
        auto A=*Levels.begin();
        for (auto It=Levels.begin()+1;It!=Levels.end();++It)
        {
            const auto& B=*It;
            const auto Outside=Vec{B.W-A.W,A.Depth-B.Depth,0.};
            G.Grid(B.Finish,Segments,1,Outside,[&](double U,double V)
            {
                return At(U,std::lerp(A.Depth,B.Depth,V),std::lerp(A.W,B.W,V),std::lerp(A.H,B.H,V));
            });
            A=B;
        }
        // Последний ряд заканчивается на внутренней крышке. У кривой
        // поперечины радиальные ряды продолжают прогиб и на лицевой грани.
        for (bool Rear:{false,true})
        {
            const auto& B=Rear ? *Levels.begin() : A;
            const double Sign=Rear ? 1. : -1.;
            const int Rings=Bow!=0. ? 14 : 2;
            G.Grid(B.Finish,Segments,Rings,Forward*Sign,[&](double U,double V)
            {
                const double T=std::lerp(.06,1.,V);
                return At(U,B.Depth,B.W*T,B.H*T);
            });
            auto& M=G.Out[1];
            const auto First=std::uint32_t(M.Vertices.size())-std::uint32_t((Rings+1)*(Segments+1));
            const auto Centre=std::uint32_t(M.Vertices.size());
            auto P=M.Vertices[First];
            P.Position[0]=float(B.Depth); P.Position[1]=float(Y); P.Position[2]=float(Z);
            P.Normal[0]=float(Sign); P.Normal[1]=0.f; P.Normal[2]=0.f;
            M.Vertices.push_back(P);
            for (int I=0;I<Segments;++I)
            {
                auto L=First+I,R=L+1;
                if (Rear) std::swap(L,R);
                M.Indices.insert(M.Indices.end(),{Centre,L,R});
            }
        }
    }

    void Assembly()
    {
        Pad(0.,0.,2.,{{5.5,2.41,2.41,Steel},{5.35,2.59,2.59,Steel},
            {4.27,2.6,2.6,Rubber},{4.12,3.92,3.92,Seam},{3.89,4.11,4.11,Vinyl},
            {3.57,4.15,4.15,Satin},{3.45,4.08,4.08,Seam},{1.04,4.41,4.41,Vinyl}});
        // Две горизонтальные спицы опущены относительно оси, оставляя
        // шкалы открытыми. Скруглённые наружные пятки входят в обод.
        for (int S:{-1,1})
        {
            const auto First=G.Out[1].Vertices.size();
            G.Box({.53,10.2*S,-6.44},{2.12,13.45,3.64},Vinyl,.81);
            for (std::size_t K=First;K<G.Out[1].Vertices.size();++K)
            {
                auto& V=G.Out[1].Vertices[K];
                const double T=Niva::Smooth(11.66,16.8,std::abs(V.Position[1]));
                V.Position[2]+=float(.69*T);
                V.Position[0]-=float(.42*T);
            }
        }
        G.Box({.84,0.,-3.81},{3.12,12.73,7.8},Rubber,1.12);
        Pad(0.,-.72,5.,{{2.69,5.73,4.63,Seam},{2.03,6.46,4.97,Vinyl},
            {.66,6.77,4.96,Grain},{.12,6.68,4.73,Satin},{-.18,6.43,4.51,Rubber},
            {-.28,6.19,4.32,Seam},{-.37,6.08,4.18,Lever},{-.72,5.87,4.01,Grain},
            {-.92,5.57,3.76,Grain},{-1.05,5.03,3.44,Grain},{-1.14,4.58,3.19,Grain}});
        Pad(0.,-6.33,7.,{{.37,14.72,1.45,Seam},{-.55,15.04,1.53,Seam},
            {-.69,14.82,1.34,Rubber},{-.79,14.61,1.19,Seam},{-.97,14.5,1.14,Satin},
            {-1.23,14.31,.99,Lever},{-1.31,14.24,.86,Lever}},.00141);
        for (int S:{-1,1})
            G.Grid(Seam,46,3,Forward*(-1.),[&](double U,double V)
            {
                const double Y=26.8*(U-.5);
                return Vec{-1.319+.00141*Y*Y-.009*std::sin(Pi*V),Y,-6.33+S*.56+.079*(V-.5)};
            });
    }

    void Legend()
    {
        // Небольшая табличка справа внизу. Буквы построены штрихами
        // в координатах руля и поворачиваются с ним без отдельного декаля.
        G.Box({-1.169,2.34,-2.45},{.143,4.16,1.19},Plate,.061);
        G.Box({-1.238,2.34,-2.45},{.055,3.96,.98},Seam,.021);
        const auto Line=[&](double X,double Y,double H,double B,double T)
        {
            const Vec A{-1.272,X+Y,-2.45+H},D{0,B-Y,T-H};
            const Vec W=D.Cross(Forward).Unit()*.074;
            G.Grid(Script,1,2,Forward*(-1.),[&](double U,double V)
                {return A+D*U+W*(V-.5)-Forward*(.012*std::sin(Pi*V));});
        };
        Line(.6,0,.316,0,-.316); Line(.6,0,-.316,.56,-.316);
        for (double X:{1.44,3.21})
        {
            Line(X,0,-.316,.29,.316); Line(X,.29,.316,.58,-.316);
            Line(X,.094,-.084,.488,-.084);
        }
        Line(2.32,0,-.316,0,.316);
        Line(2.32,0,.316,.4,.316); Line(2.32,.4,.316,.583,.14);
        Line(2.32,.583,.14,.583,-.14); Line(2.32,.583,-.14,.4,-.316);
        Line(2.32,.4,-.316,0,-.316);
    }
};

inline bool Build(FRefinedSection& Trim)
{
    Wheel Driver;
    Driver.Hoop();
    Driver.Assembly();
    Driver.Legend();
    if (!Driver.G.Valid) return false;
    Trim=std::move(Driver.G.Out[1]);
    const auto Origin=PosadkaFleet::Cabin(0).Pivot;
    for (auto& V:Trim.Vertices)
    {
        const auto P=Tilt(Niva::Point(V));
        const auto N=Tilt({V.Normal[0],V.Normal[1],V.Normal[2]});
        V.Position[0]=float(P.X+Origin.X);
        V.Position[1]=float(P.Y+Origin.Y);
        V.Position[2]=float(P.Z+Origin.Z);
        V.Normal[0]=float(N.X); V.Normal[1]=float(N.Y); V.Normal[2]=float(N.Z);
    }
    return !Trim.Indices.empty();
}
}
