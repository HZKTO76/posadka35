// Пелерина Утюга. Сантиметры UE в исходной позе P35W, одна секция MI_1.
#pragma once
#include "PosadkaHandset.h"
#include <algorithm>
#include <utility>

namespace PosadkaEncore
{
namespace CapeDetail
{
using PosadkaStory::Handset::Mesh;
using PosadkaStory::Handset::Finish;
using P=PosadkaStory::Handset::Point;
constexpr double Tau=2.*std::numbers::pi;
constexpr Finish Snow{0xb9b3aa,.89f,0},Pink{0xdc667c,.33f,0},Light{0xe8889b,.29f,0},
    Gold{0xf09226,.23f,.89f},Dark{0x1a0a03,.44f,.55f},Cream{0xe4d5c7,.68f,0};
inline P Sum(P A,P B){return {A.X+B.X,A.Y+B.Y,A.Z+B.Z};}
inline P Scale(P A,double K){return {A.X*K,A.Y*K,A.Z*K};}
inline P Diff(P A,P B){return Sum(A,Scale(B,-1.));}
inline P Cross(P A,P B){return {A.Y*B.Z-A.Z*B.Y,A.Z*B.X-A.X*B.Z,A.X*B.Y-A.Y*B.X};}
inline P Unit(P A){return Scale(A,1./std::max(1.e-12,std::sqrt(A.X*A.X+A.Y*A.Y+A.Z*A.Z)));}
inline Finish Tint(Finish F,double Bright)
{
    const auto Byte=[&](int S){return unsigned(std::clamp(((F.RGB>>S)&255)*Bright,0.,255.))<<S;};
    return {Byte(16)|Byte(8)|Byte(0),F.Rough,F.Metal};
}
inline double Ease(double U)
{
    U=std::clamp(U,0.,1.);
    return U*U*(3.-2.*U);
}
struct Shape
{
    Mesh M;
    std::uint32_t Seed=713;
    double Random()
    {
        Seed=1664525u*Seed+1013904223u;
        return (Seed>>8)/16777216.;
    }
    // Стежки ворса начинаются в полотне. Наклон по расчёсу и рассеянные
    // нормали дают мягкий край без карт прозрачности и сортировки прядей.
    template<class Surface,class Dye>
    void Cloth(int Around,int Steps,Surface Position,Dye Colour,int Tufts=0,bool Loop=true)
    {
        using Id=Mesh::Index;
        const auto Base=Id(M.Vertices.size());
        const Id Row=Around+int(!Loop);
        const auto Tangent=[&](double A,double T)
        {
            return Unit(Diff(Position(A+.0001,T),Position(A-.0001,T)));
        };
        const auto Along=[&](double A,double T)
        {
            return Unit(Diff(Position(A,std::min(1.,T+.0001)),Position(A,std::max(0.,T-.0001))));
        };
        for (int I=0;I<=Steps;++I)
        {
            const double T=double(I)/Steps;
            for (Id J=0;J<Row;++J)
            {
                const double A=Tau*J/Around;
                const P N=Unit(Cross(Tangent(A,T),Along(A,T)));
                M.Add(Position(A,T),N,Tint(Colour(A,T),Tufts ? .75+.32*Random():1.));
                if (I==Steps || J==Id(Around)) continue;
                const Id L=Base+I*Row+J,R=Base+I*Row+(J+1)%Row;
                M.Indices.insert(M.Indices.end(),{L,L+Row,R,R,L+Row,R+Row});
            }
        }
        for (int I=0;I<Tufts;++I)
        {
            const double A=Tau*Random(),T=Random(),W=.075+.14*Random();
            const P U=Tangent(A,T),V=Along(A,T),N=Unit(Cross(U,V)),At=Position(A,T);
            const double K=.43+.76*Random(),Drift=Random()-.5;
            const P Root=Sum(At,Scale(N,-.13)),Tip=Sum(At,Sum(Scale(N,K*.69),Sum(Scale(U,Drift),Scale(V,-K*.71))));
            const Id L=Id(M.Vertices.size());
            const auto F=Tint(Colour(A,T),.84+.32*Random());
            M.Add(Sum(Root,Scale(U,-W)),Unit(Sum(N,Scale(U,-.25))),F);
            M.Add(Sum(Root,Scale(U,W)),Unit(Sum(N,Scale(U,.25))),F);
            M.Add(Tip,Unit(Sum(N,Scale(V,.28))),Tint(F,1.14));
            M.Indices.insert(M.Indices.end(),{L,L+1,L+2});
        }
    }
    void Bell(P Centre)
    {
        using PosadkaStory::Handset::Axis;
        M.Part(Centre,Axis::Top,0,0,9,{
            {-1.48,.12,-90,Gold},{-1.43,.42,-74,Gold},{-1.24,.81,-56,Gold},
            {-.93,1.14,-39,Gold},{-.51,1.38,-19,Gold},{-.11,1.47,-4,Gold},
            {-.08,1.55,-37,Gold},{0,1.59,0,Gold},{.08,1.55,37,Gold},{.11,1.47,4,Gold},
            {.51,1.38,19,Gold},{.93,1.14,39,Gold},{1.24,.81,56,Gold},
            {1.43,.42,74,Gold},{1.48,.12,90,Gold}});
        // Прорезь и круглые отверстия литого бубенца.
        M.Part(Sum(Centre,{1.415,0,-.42}),Axis::Back,0,.35,5,
            {{-.21,.061,-90,Dark},{.071,.061,90,Dark}});
        for (double Side:{-1.,1.})
            M.Part(Sum(Centre,{1.32,Side*.43,-.48}),Axis::Back,0,0,5,
                {{-.2,.153,-90,Dark},{.065,.153,90,Dark}});
        Cloth(10,32,[&](double A,double T)
        {
            const double R=.41+.108*std::cos(A);
            return Sum(Centre,{.108*std::sin(A),R*std::sin(Tau*T),1.63+R*std::cos(Tau*T)});
        },[](double,double){return Gold;});
    }

    void Bow()
    {
        // Две петли с сильной сборкой у узла и закруглённым внешним сгибом.
        for (double S:{-1.,1.})
        {
            Cloth(40,24,[=](double A,double T)->P
            {
                const double U=.5-.5*std::cos(T*Tau*.5),B=std::sin(T*Tau*.5);
                const double F=.85+2.95*U,H=(.092+B)*(.79+.8*U);
                const double Ripple=.38*std::sin(8.*std::sin(A)+2.*U)*B;
                return {14.4-.62*U+H*std::cos(A)+Ripple,S*(.81+7.1*U),
                        146.2+.67*U-S*F*std::sin(A)};
            },[](double A,double T){return Tint(Light,.86+.13*std::cos(A)+.07*T);});
            Cloth(20,20,[=](double A,double T)->P
            {
                const double K=-S*std::sin(A);
                return {14.73+3.*T+.42*std::sin(6*T+K)+.135*std::cos(A),
                        S*(1.+3.9*T+K*(1.32+.36*T)),146.-9.1*T+T*T*(1.-std::abs(K))};
            },[](double,double){return Pink;});
        }
        using PosadkaStory::Handset::Axis;
        M.Part({15.47,0,146.27},Axis::Back,.79,1.04,5,{
            {-1.19,.34,-90,Pink},{-.91,.68,-35,Pink},{.37,.68,0,Light},
            {.64,.57,39,Light},{.8,.23,89,Light}});
        // Неподвижная скоба на банте проходит через подвижное ушко.
        Cloth(10,28,[](double A,double T)->P
        {
            const double R=.88+.09*std::cos(A);
            return {16.37+R*std::cos(Tau*T),.09*std::sin(A),144.82+R*std::sin(Tau*T)};
        },[](double,double){return Gold;});
    }

    void Tail()
    {
        // Мягкая дуга от спины за левое плечо, кончик слегка загнут вниз.
        Cloth(32,60,[](double A,double T)->P
        {
            const double Theta=std::atan2(6.5-23.37*std::cos(4.36*T),52.-73.*std::pow(T,4.));
            const double Y=-17.6-6.5*T+5.4*std::sin(4.36*T);
            const double Z=122.+52.*T-14.6*std::pow(T,5.);
            const double R=(2.46+.74*T+.17*std::sin(13.*A+4*T))*
                std::sqrt(std::min(1.,.0002+(1.-T)*9.));
            return {-12.6-1.84*std::sin(T*3.14)+R*std::cos(A),
                Y+R*std::sin(A)*std::cos(Theta),Z+R*std::sin(A)*std::sin(Theta)};
        },[](double A,double T)
        {
            return T>.739+.014*std::sin(7.*A) ? Finish{0xe05b84,.81f,0}:Snow;
        },3800);
    }

    // Радиусы сняты с контуров футболки «Бирюза» в P35W, слот 1.
    static P Surface(double A,double T,double Wrinkle)
    {
        // Боковые проймы под рукава. Ворот остаётся на шее, а на крутом
        // участке кромки уменьшается глубина сборки, чтобы ворс не выворачивался.
        const double Lift=Wrinkle>0 ? Ease((std::abs(std::sin(A))-.41)/.34):0.;
        Wrinkle*=1.-.98*Lift;
        T+=.716*Lift*(1.-T);
        struct Size {double Z,X,Y,C;};
        constexpr Size Profile[]={{108,16.66,28.1,3.1},{116.,16.2,27.6,2.65},
            {125.,15.97,27.95,2.},{133.,16.12,28.8,1.75},{138,15.5,28.4,1.52},
            {142,14.34,27.45,1.43},{145,13.0,26.1,1.46},{148,11.3,23.5,1.34},
            {151,9.23,19.4,1.17},{153,8.2,14.5,1.11},{153.4,7.34,8.1,1.32}};
        const int I=std::min(9,int(10*T));
        const auto L=Profile[I],H=Profile[I+1];
        const auto Blend=[&](double X,double Y){return X+(Y-X)*(10*T-I);};
        const double C=std::cos(A),S=std::sin(A);
        const double Fold=Wrinkle*(.31*std::sin(22*A+T*3.)+.18*std::sin(43.*A-6*T)+.15*std::sin(55.*A+29*T))
                        *(1.-.93*Ease((T-.78)*6.));
        const double Neck=Ease((T-.75)*4)*std::max(0.,C);
        return {Blend(L.C,H.C)+C*(Blend(L.X,H.X)+Fold+1.5*std::max(0.,-C)*(1.-Ease((T-.3)*3.)))+Neck*.8,
                S*(Blend(L.Y,H.Y)+Fold),Blend(L.Z,H.Z)-.8*Neck+1.25*std::cos(3.*A)*std::max(0.,1.-6.*T)};
    }
    void Collar()
    {
        Cloth(20,116,[](double A,double T)->P
        {
            const double C=std::cos(Tau*T),S=std::sin(Tau*T);
            const double Fluff=(1.+.13*std::sin(35.*Tau*T+3.*A)+.09*std::cos(17.*Tau*T-4.*A));
            return {1.88+C*(9.67+2.19*Fluff*std::cos(A)),
                    S*(11.94+2.25*Fluff*std::cos(A)),151.87-1.58*C-1.85*Fluff*std::sin(A)};
        },[](double,double){return Snow;},2800);
        // Продолжение белых шнуров за мягким воротником. Оба кончика
        // уходят за узел, а не обрываются на внешней стороне ленты.
        for (double S:{-1.,1.})
            Cloth(8,22,[=](double A,double T)->P
            {
                const double X=10.+5.*T+1.42*std::sin(3.14*T);
                const double Y=S*(7.5-6.94*T);
                return {X+.118*std::cos(A),Y-.118*std::sin(A),152.-6.*T};
            },[](double,double){return Cream;});
    }
    void Mantle()
    {
        Cloth(144,51,[](double A,double T){return Surface(A,T,1.);},[](double,double){return Snow;},9450);
        // Розовые ленты огибают плечи. Края собраны к шву,
        // по сгибу идёт более светлый узкий кант.
        for (double S:{-1.,1.})
        {
            Cloth(24,160,[=](double A,double T)
            {
                const double Q=S*std::sin(A),Flare=.66+.34*std::cos(Tau*14.*T);
                const double U=.206+.582*T;
                const double Angle=S*(.43+.05*std::sin(T*4)+.12*Q);
                const auto P0=Surface(Angle,U,0.);

                const double Depth=.97+.32*std::cos(A)+Q*Q*1.02*Flare;
                return P{P0.X+.82*Depth,P0.Y+S*Depth*.71,P0.Z+Q*.035*std::cos(Tau*14*T)};
            },[](double A,double T){return Tint(std::abs(std::sin(A))>.97 ? Cream:Pink,
                .89+.09*std::cos(A)+.12*std::sin(Tau*14*T));});
        }
    }
};
}

inline PosadkaStory::Handset::Mesh Cape()
{
    CapeDetail::Shape Garment;
    Garment.M.Vertices.reserve(74000);
    Garment.M.Indices.reserve(195000);
    Garment.Tail();
    Garment.Mantle();
    Garment.Collar();
    Garment.Bow();
    return std::move(Garment.M);
}
}
