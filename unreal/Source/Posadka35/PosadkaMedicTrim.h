// №22. Санитарный фургон. Индивидуальная окраска, оптика и шасси.
// Координаты в см UE. Отделка MI_1 как у прочих предметов главы.
#pragma once
#include "PosadkaRiverProps.h"
#include <string_view>

namespace PosadkaMedic
{
using PosadkaStory::Handset::Mesh;
namespace Van
{
using namespace PosadkaStory::FirstDeck::Detail;
using PosadkaStory::Handset::Axis;
using PosadkaStory::Handset::Finish;
using PosadkaStory::Handset::Point;
constexpr Finish Cream{0xbdbbab,.365f,.08f},Roof{0xaaa994,.51f,.075f},
    Lower{0x83806e,.63f,.13f},Tread{0x080808,.78f,.01f},Sidewall{0x0d0c0b,.67f,.015f},
    Rim{0x626457,.49f,.5f},Band{0x9a0504,.345f,.045f},Letter{0xe1e0cd,.39f,.025f},
    Edge{0x22272a,.56f,.24f},Gasket{0x080807,.65f,.025f},Tint{0x0a141b,.14f,.14f},
    Frost{0x424e50,.24f,.06f},Pane{0x657775,.086f,.015f},Lining{0x667b78,.69f,.035f},
    Seat{0x112329,.64f,.035f},Floor{0x283332,.86f,.05f},Horn{0x212427,.47f,.08f},
    Lamp{0xbfbda1,.134f,.41f},Tail{0x730302,.19f,.055f},Indicator{0xb73204,.22f,.062f},
    Blue{0x00124e,.164f,.075f},Lens{0x032bb2,.14f,.12f},Mirror{0x555f63,.126f,.83f};

// Местная поверхность с нормалью +X. Sign=±1 поворачивает к борту,
// Sign=0 — к корме. Знаки, скосы и порядок обхода сохраняются.
inline void FaceOut(Mesh& M,std::size_t From,double Sign)
{
    for (auto I=From;I<M.Vertices.size();++I)
        for (auto* P:{M.Vertices[I].Position,M.Vertices[I].Normal})
        {
            const float X=P[0],Y=P[1];
            P[0]=Sign ? -float(Sign)*Y:-X;
            P[1]=Sign ? float(Sign)*X:-Y;
        }
}

// Наружный кант штамповки. Один зализ вместо шести колец у мелких деталей.
inline void Pad(Mesh& M,Point P,double W,double H,double D,double R,Finish F,int N=3)
{
    const double B=std::min(.41*D,.48*R);
    M.Part(P,Axis::Back,W*.5-R,H*.5-R,N,{{0.,R,-58.,F},
        {D-B,R,0.,F},{D-.29*B,R-.29*B,46.,F},{D,R-B,90.,F}});
}

// Сколы сгруппированы у изнашиваемых кромок. Своя фаза у каждой панели.
inline void Wear(Mesh& M,double X,double Y,double Z,double Width,double Height,int Count,int Seed)
{
    unsigned State=unsigned(Seed)*497u;
    const auto Grain=[&](){State=1664525u*State+1013904223u;return double(State>>8)/16777216.;};
    for (int I=0;I<Count;++I)
    {
        const double A=Grain()-.5,B=(Grain()-.5)*(1.-2.6*A*A);
        const Point P{X+.002*I,Y+A*Width,Z+B*Height};
        const double U=.11+.91*std::pow(Grain(),2.),V=.073+.41*Grain();
        const Finish F=I%3 ? Finish{0x462815,.88f,.06f}:Finish{0x716353,.83f,.16f};
        const auto K=Mesh::Index(M.Vertices.size());
        M.Add(P,{1,0,0},F);
        for (int J=0;J<6;++J)
        {
            const double T=J*Pi/3.,R=.51+.55*Grain();
            M.Add({P.X,P.Y+U*R*std::cos(T),P.Z+V*R*std::sin(T)},{1,0,0},F);
        }
        for (unsigned J=0;J<6;++J) M.Indices.insert(M.Indices.end(),{K,K+1+(J+1)%6,K+1+J});
    }
}

inline void LensCap(Mesh& M,Point P,double R,Finish F)
{
    M.Part(P,Axis::Back,0.,0.,7,{
        {0.,R,-67.,Gasket},{.44,R,0.,Gasket},{.96,R-.66,56.,Nickel},
        {1.,R-.97,90.,Nickel},{1.14,R-1.2,50.,F},{1.61,R-1.69,76.,F},
        {1.89,.38*R,88.,F}});
}

// Отдельные штрихи нанесённой краски. Дуги нарисованы в координатах
// вывески, так что и на правом, и на левом борту текст читается снаружи.
inline void Type(Mesh& M,Point Centre,std::u32string_view Text,double Height,Finish Ink)
{
    const double K=Height/10.;
    const double Weight=.82;
    for (std::size_t I=0;I<Text.size();++I)
    {
        const auto Line=[&](std::initializer_list<std::array<double,2>> Path)
        {
            const auto Base=Mesh::Index(M.Vertices.size());
            for (auto P=Path.begin();P!=Path.end();++P)
            {
                const auto Unit2=[](const auto& A,const auto& B)
                {
                    const double U=B[0]-A[0],V=B[1]-A[1],D=std::hypot(U,V);
                    return Point{U/D,V/D,0.};
                };
                const auto A=P==Path.begin() ? Unit2(*P,P[1]):Unit2(P[-1],*P);
                const auto B=P+1==Path.end() ? A:Unit2(*P,P[1]);
                const double Width=Weight/(1.+A.X*B.X+A.Y*B.Y);
                const double U=(*P)[0]+(double(I)-double(Text.size()-1)*.5)*9.64-3.;
                const double V=(*P)[1]-5.;
                for (double Side:{-1.,1.})
                    M.Add({Centre.X,Centre.Y-K*(U-Side*Width*(A.Y+B.Y)),
                           Centre.Z+K*(V+Side*Width*(A.X+B.X))},{1.,0.,0.},Ink);
                if (P!=Path.begin())
                {
                    const auto J=Base+2*Mesh::Index(P-Path.begin());
                    M.Indices.insert(M.Indices.end(),{J-2,J,J-1,J,J+1,J-1});
                }
            }
        };
        switch (Text[I])
        {
        case U'С': Line({{6,7},{6,8},{5.45,9.22},{4.2,10},{1.8,10},{.58,9.3},{0,8},{0,2},{.57,.7},{1.8,0},{4.2,0},{5.45,.78},{6,2},{6,3}}); break;
        case U'К': Line({{0,10.8},{0,-.8}}); Line({{6.28,10.53},{1.8,5},{6.3,-.5}}); Line({{0,5},{2.7,5}}); break;
        case U'0': case U'О': Line({{3.1,0},{1.82,0},{.62,.64},{0,2},{0,8},{.62,9.36},{1.82,10},{4.18,10},{5.38,9.36},{6,8},{6,2},{5.38,.64},{4.18,0},{2.92,0}}); break;
        case U'Р': Line({{0,-.8},{0,10},{4.4,10},{5.6,9.37},{6,8.4},{6,6.85},{5.5,5.67},{4.32,5},{0,5}}); break;
        case U'А': Line({{-.22,-.45},{2.87,10.41}}); Line({{3.13,10.41},{6.22,-.45}}); Line({{.8,3},{5.2,3}}); break;
        case U'Я': Line({{6,-.8},{6,10},{1.7,10},{.5,9.37},{0,8.4},{0,6.85},{.5,5.67},{1.7,5},{6,5}}); Line({{3.3,5.35},{-.12,-.5}}); break;
        case U'Б': Line({{6,10},{0,10},{0,0},{4.45,0},{5.57,.65},{6,2},{6,3.35},{5.57,4.45},{4.31,5},{0,5}}); break;
        case U'Н': Line({{0,10.8},{0,-.8}}); Line({{6,10.8},{6,-.8}}); Line({{0,5},{6,5}}); break;
        case U'З': Line({{0,8},{.65,9.42},{2,10},{4.15,10},{5.58,9.23},{6,8},{6,7},{5.45,5.8},{3.6,5},{1.6,5}}); Line({{3.6,5},{5.55,4.12},{6,3},{6,2},{5.57,.65},{4.4,0},{1.85,0},{.48,.77},{0,2}}); break;
        case U'У': Line({{-.15,10.3},{3.25,3.9}}); Line({{6.34,10.4},{1.87,1},{.87,.16},{-.3,.11}}); break;
        case U'П': Line({{0,-.8},{0,10},{6,10},{6,-.8}}); break;
        case U'М': Line({{0,-.8},{0,9.9}}); Line({{.1,10.3},{3,4.3},{5.9,10.3}}); Line({{6,9.9},{6,-.8}}); break;
        case U'Щ': Line({{0,10.8},{0,0},{6,0},{6,10.8}}); Line({{3,10.8},{3,0}}); Line({{5.8,0},{7.3,0},{7.3,-2.6}}); break;
        case U'Ь': Line({{0,10.8},{0,0},{4.45,0},{5.57,.65},{6,2},{6,3.35},{5.57,4.45},{4.31,5},{0,5}}); break;
        case U'Х': Line({{0,10.45},{6,-.45}}); Line({{0,-.45},{6,10.45}}); break;
        case U'В': Line({{3,5},{4.26,5},{5.45,5.8},{6,7},{6,8.22},{5.45,9.33},{4.26,10},{0,10},{0,0},{4.26,0},{5.45,.67},{6,1.78},{6,3},{5.45,4.2},{4.26,5},{0,5}}); break;
        case U'1': Line({{.6,7.35},{3.7,10},{3.7,-.8}}); break;
        case U'3': Line({{0,7.82},{.48,9.2},{1.75,10},{4.15,10},{5.55,9.25},{6,8.1},{6,6.88},{5.26,5.62},{4.1,5},{2.65,5}}); Line({{3.85,5},{5.26,4.38},{6,3.12},{6,1.9},{5.55,.75},{4.15,0},{1.75,0},{.48,.8},{0,2.18}}); break;
        case U'5': Line({{6.44,10},{.5,10},{.32,5.1},{4.15,5.1},{5.36,4.46},{6,3.16},{6,1.92},{5.45,.76},{4.15,0},{1.75,0},{.44,.82},{0,2.18}}); break;
        default: break;
        }
    }
}

inline void Beacon(Mesh& M,double Side)
{
    M.Part({116.,47.*Side,224.85},Axis::Top,0.,0.,10,{
        {-1.,11.4,-83.,Rubber},{1.2,11.4,17.,Rubber},{1.62,10.91,69.,Horn},
        {2.,10.65,31.,Horn},{3.28,10.65,0.,Horn},{3.6,10.01,84.,Steel},
        {3.75,9.73,35.,Blue},{4.41,9.66,0.,Blue},{5.09,9.58,3.,Lens},
        {7.,9.43,4.,Lens},{7.2,9.26,23.,Blue},{7.41,9.36,-20.,Lens},
        {9.07,9.28,4.,Lens},{9.3,9.08,45.,Blue},{9.52,9.14,-17.,Lens},
        {11.4,8.94,8.,Lens},{12.,8.33,31.,Lens},{12.48,7.26,71.,Blue},
        {12.86,3.64,89.,Blue}});
}
}

inline Mesh Wheel(int Side)
{
    using namespace Van;
    Mesh M;
    // 16-дюймовая штамповка. Два водоотводящих канала, риски
    // плечевых блоков и выпуклые пояса на боковине.
    M.Part({},Axis::Back,0.,0.,14,{
        {-8.,21.2,-91.,Edge},{-9.45,22.,-90.,Sidewall},{-10.65,28.,-85.,Sidewall},
        {-10.4,32.6,-78.,Sidewall},{-9.54,35.7,-58.,Tread},{-7.2,37.,-17.,Tread},
        {-3.43,37.,0.,Tread},{-3.26,36.28,56.,Tread},{-2.6,36.28,0.,Tread},
        {-2.42,37.,-55.,Tread},{2.42,37.,0.,Tread},{2.6,36.28,55.,Tread},
        {3.26,36.28,0.,Tread},{3.43,37.,-56.,Tread},{7.2,37.,17.,Tread},
        {9.54,35.7,58.,Tread},{10.35,32.7,75.,Sidewall},{10.7,31.9,84.,Sidewall},
        {10.64,31.6,99.,Tread},{10.7,31.2,79.,Sidewall},{10.84,28.,90.,Sidewall},
        {10.65,24.2,97.,Sidewall},{9.8,21.84,118.,Tread},{10.02,21.24,83.,Rim},
        {10.64,20.95,61.,Rim},{10.67,20.41,115.,Rim},{9.89,19.97,156.,Rim},
        {6.24,18.02,123.,Rim},{5.35,16.49,90.,Rim},{6.32,13.42,64.,Rim},
        {8.13,11.62,46.,Rim},{8.9,10.21,67.,Rim},{8.99,7.,90.,Rim},
        {9.37,6.36,59.,Edge},{11.57,5.96,16.,Steel},{11.79,5.34,66.,Steel},
        {11.8,4.89,90.,Edge}});
    for (int I=0;I<5;++I)
    {
        const double A=I*2.*Pi/5.,B=A+Pi/5.;
        Pad(M,{5.49,15.6*std::cos(A),15.6*std::sin(A)},5.7,5.7,1.24,2.85,Felt);
        Pad(M,{8.86,8.4*std::cos(B),8.4*std::sin(B)},3.13,3.13,2.04,1.565,Nickel,2);
    }
    for (int I=0;I<28;++I) for (double S:{-1.,1.})
    {
        const double A=(4*I+1)*Pi/56.;
        const auto K=Mesh::Index(M.Vertices.size());
        for (double U:{4.1,7.1}) for (double D:{-.009,.009})
        {
            const double T=A+D+(U-5.6)*.012*S;
            const Point N{0.,std::cos(T),std::sin(T)};
            M.Add({U*S,36.997*N.Y,36.997*N.Z},N,Felt);
        }
        M.Indices.insert(M.Indices.end(),S<0. ? std::initializer_list<Mesh::Index>{K,K+1,K+2,K+1,K+3,K+2}:
            std::initializer_list<Mesh::Index>{K,K+2,K+1,K+1,K+2,K+3});
    }
    FaceOut(M,0,double(Side));
    return M;
}
}
