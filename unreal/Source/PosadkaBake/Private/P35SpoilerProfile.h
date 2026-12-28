// Замкнутые профили и крепёж съёмных накладок на крышке багажника.
#pragma once
#include "P35Vintage.h"

namespace PosadkaBake::SpoilerProfile
{
using Coachwork::V3;
using Coachwork::FrontTrim::Finish;
using Vintage::Grid;
constexpr Finish Washer{0x444647,.32f,.68f},Zinc{0x85857d,.27f,.84f},Socket{0x08090a,.47f,.24f};
constexpr double Tau=std::numbers::pi*2.;

inline FVertex Metal(V3 P,Finish F)
{
    FVertex V{{float(P.X),float(P.Y),float(P.Z)},{},{},{255,255,255,255}};
    Vintage::FinishVertex(V,F);
    return V;
}

// У двух граней вдоль линии разъёма формы общая касательная.
inline void Smooth(FVertex& A,FVertex& B)
{
    const auto L=std::hypot(A.Normal[0]+B.Normal[0],A.Normal[1]+B.Normal[1],A.Normal[2]+B.Normal[2]);
    if (L<.01) return;
    for (int K=0;K<3;++K) A.Normal[K]=B.Normal[K]=float((A.Normal[K]+B.Normal[K])/L);
}

template<class Sample>
inline void Collar(FRefinedSection& M,int N,int Rows,bool Flip,Sample Surface)
{
    const auto Start=M.Vertices.size();
    Grid(M,N,Rows,Surface,Flip);
    for (int J=0;J<=Rows;++J)
    {
        auto I=Start+J*(N+1);
        Smooth(M.Vertices[I],M.Vertices[I+N]);
    }
}

// Замкнутые продольные сечения от нижней кромки к носку и обратно.
// На законцовках у плоской грани свои нормали и общий контур с пером.
template<class Sample>
inline void Span(FRefinedSection& M,int Width,int Rows,Sample Surface)
{
    const auto First=M.Vertices.size();
    Grid(M,Width,Rows,[&](double U,double V)
    {
        return Surface(int(std::lround(U*Width)),int(std::lround(V*Rows)),U,V);
    });
    for (int I=0;I<=Width;++I)
        Smooth(M.Vertices[First+I],M.Vertices[First+Rows*(Width+1)+I]);
    for (int S:{-1,1})
    {
        const int I=S>0 ? Width : 0;
        const auto Base=std::uint32_t(M.Vertices.size());
        for (int J=-1;J<Rows;++J)
        {
            auto A=J<0 ? Surface(I,-1,S>0 ? 1. : 0.,.5) : M.Vertices[First+I+J*(Width+1)];
            A.Normal[0]=A.Normal[2]=0.f;
            A.Normal[1]=float(S);
            M.Vertices.push_back(A);
        }
        for (int J=0;J<Rows;++J)
        {
            const auto A=Base+1+J,B=Base+1+(J+1)%Rows;
            M.Indices.insert(M.Indices.end(),{Base,S>0 ? A : B,S>0 ? B : A});
        }
    }
}

inline void Bolt(FRefinedSection& Trim,V3 Head,double Slope)
{
    // Шайба, цинкованная головка и углубление под шестигранник.
    struct Row {double R,H; Finish F;};
    constexpr Row Rows[]={{.69,-.144,Socket},{.69,.006,Washer},{.65,.051,Washer},
        {.56,.064,Zinc},{.53,.067,Washer},{.497,.231,Zinc},{.46,.284,Zinc},
        {.31,.321,Zinc},{.23,.319,Socket},{.205,.286,Socket},{.205,.141,Socket},{.048,.141,Socket}};
    Collar(Trim,24,int(std::size(Rows))-1,false,[&](double U,double V)
    {
        const auto I=std::lround(V*(std::size(Rows)-1));
        const auto P=Rows[I];
        const double A=Tau*U;
        const double R=I<8 ? P.R : P.R*std::cos(Tau/12.)/std::cos(std::remainder(A,Tau/6.));
        const double X=R*std::cos(A);
        return Metal({Head.X+X,Head.Y+R*std::sin(A),Head.Z+P.H+Slope*X},P.F);
    });
    const auto Cap=std::uint32_t(Trim.Vertices.size());
    auto Center=Metal({Head.X,Head.Y,Head.Z+.141},Socket);
    Center.Normal[2]=float(1./std::hypot(1.,Slope));
    Center.Normal[0]=float(-Slope*Center.Normal[2]);
    Trim.Vertices.push_back(Center);
    for (unsigned I=Cap-25;I<Cap-1;++I)
        Trim.Indices.insert(Trim.Indices.end(),{Cap,I+1,I});
}
}
