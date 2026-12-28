// Внешняя полоса между выштамповкой и закруглением плеча.
// При разбиении только ребра у первого кольца четыре грани сходятся в
// одну точку следующего ряда. Две другие диагонали уменьшают перекос
// при обжатии. Граница полосы, выштамповка и сам профиль остаются общими.
#pragma once
#include "P35FactoryRim.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace PosadkaBake::TyreFlex
{
inline bool AlignShoulder(FRefinedSection& Part,int Side)
{
    using Id=std::uint32_t;
    using Sector=std::array<Id,24>;
    const auto& V=Part.Vertices;
    auto& I=Part.Indices;
    if ((Side!=-1 && Side!=1) || I.size()%3) return false;
    const auto On=[&](Id J,double Height,double Radius,double U)
    {
        if (J>=V.size()) return false;
        const auto& P=V[J];
        return std::abs(Side*P.Position[1]-Height)<.0001 && std::abs(FactoryRim::Radius(P)-Radius)<.0002 &&
               std::abs(P.UV[0]-U)<.0001 && std::abs(P.UV[1]+12.)<.0001;
    };
    // Сначала распознать всю полосу. При ином профиле сохраняем исходные индексы.
    constexpr int Count=48;
    constexpr std::size_t Step=Sector{}.size();
    constexpr double Pitch=6.28318530717958647693/Count;
    std::size_t First=0;
    for (;First+Step<=I.size();First+=3)
    {
        const auto* T=I.data()+First;
        if (T[0]==T[3] && T[1]==T[5] && T[0]==T[6] &&
            (On(T[0],8.6625,26.148,-12.75) || On(T[0],8.6625,26.868,-12.75))) break;
    }
    if (First+Count*Step>I.size()) return false;
    const bool Tall=On(I[First],8.6625,26.148,-12.75);
    const double R=Tall ? 26.148 : 26.868,H=Tall ? 26.8 : 27.232;
    // Уточнение TyreFlex берёт середины по хорде, а не по дуге.
    const double Quarter=R*std::sqrt(1.-.375*(1.-std::cos(Pitch)));
    const double Mid=R*std::cos(.5*Pitch);
    for (int K=0;K<Count;++K)
    {
        const auto* T=I.data()+First+K*Step;
        const auto A=T[0],B=T[7],C=T[10],D=T[13],E=T[16];
        const auto U=T[2],W=T[1],X=T[4],Y=T[19],Z=T[22];
        const Sector Input={A,W,U,A,X,W,A,B,X,B,C,X,C,D,X,D,E,X,E,Y,X,E,Z,Y};
        if (!std::equal(Input.begin(),Input.end(),T)) return false;
        for (Id J:{U,W,X,Y,Z}) if (!On(J,8.52,H,-12.79)) return false;
        if (!On(A,8.6625,R,-12.75) || !On(B,8.6625,Quarter,-12.75) ||
            !On(C,8.6625,Mid,-12.75) || !On(D,8.6625,Quarter,-12.75) ||
            !On(E,8.6625,R,-12.75)) return false;
        // Замыкание проверяется по координатам. На шве UV индексы могут отличаться.
        const auto* Next=I.data()+First+((K+1)%Count)*Step;
        const auto SamePoint=[&](Id J,Id L)
        {
            if (L>=V.size()) return false;
            for (int Axis=0;Axis<3;++Axis)
                if (std::abs(V[J].Position[Axis]-V[L].Position[Axis])>.0001f) return false;
            return true;
        };
        if (!SamePoint(E,Next[0]) || !SamePoint(Z,Next[2])) return false;
        // Убедиться, что угловое смещение обоих рядов соответствует
        // исходному профилю. Знак должен меняться вместе со стороной.
        const auto Angle=[&](Id J)
        {
            const auto* P=V[A].Position;
            const auto* Q=V[J].Position;
            return -Side*std::atan2(double(P[0])*Q[2]-double(P[2])*Q[0],double(P[0])*Q[0]+double(P[2])*Q[2]);
        };
        const auto Aligned=[&](Id J,double Fraction){return std::abs(Angle(J)-Pitch*Fraction)<.0001;};
        if (!Aligned(B,.25) || !Aligned(C,.5) || !Aligned(D,.75) || !Aligned(E,1.) ||
            !Aligned(U,.165) || !Aligned(W,.249) || !Aligned(X,.655) ||
            !Aligned(Y,1.081) || !Aligned(Z,1.165)) return false;
    }
    for (int K=0;K<Count;++K)
    {
        auto* T=I.data()+First+K*Step;
        const auto A=T[0],B=T[7],C=T[10],W=T[1],X=T[4];
        // Пограничные рёбра A-W-X-C-B-A не меняются.
        // Вместо A-X, B-X соединяем внутренние опоры B, C с W.
        const Id Output[]={A,B,W,B,C,W,C,X,W};
        std::copy_n(Output,9,T+3);
    }
    return true;
}
}
