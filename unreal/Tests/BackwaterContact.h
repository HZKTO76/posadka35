#pragma once
#include "PosadkaBackwaterSet.h"

namespace BackwaterContact
{
namespace X=PosadkaBackwater;
using namespace PosadkaStarlet::Room::Craft;
using X::Set::Mesh;

inline double Dot(Point P,Point Q){return P.X*Q.X+P.Y*Q.Y+P.Z*Q.Z;}
struct Tri
{
    Point A,B,C,Min,Max;
    Tri(Point U,Point V,Point W):A(U),B(V),C(W),
        Min{std::min({U.X,V.X,W.X}),std::min({U.Y,V.Y,W.Y}),std::min({U.Z,V.Z,W.Z})},
        Max{std::max({U.X,V.X,W.X}),std::max({U.Y,V.Y,W.Y}),std::max({U.Z,V.Z,W.Z})}{}
    bool Bounds(const Tri& Q) const
    {
        return Min.X<=Q.Max.X && Q.Min.X<=Max.X && Min.Y<=Q.Max.Y && Q.Min.Y<=Max.Y &&
               Min.Z<=Q.Max.Z && Q.Min.Z<=Max.Z;
    }
};

// Разделяющие оси двух треугольников. Проверяем нормали, попарные
// произведения рёбер и оси в плоскости для совпадающих плоскостей.
inline bool Intersect(const Tri& P,const Tri& Q)
{
    const Point E[]{Minus(P.B,P.A),Minus(P.C,P.B),Minus(P.A,P.C)};
    const Point F[]{Minus(Q.B,Q.A),Minus(Q.C,Q.B),Minus(Q.A,Q.C)};
    const Point N=Cross(E[0],E[1]),M=Cross(F[0],F[1]);
    if (Dot(N,N)<1.e-18 || Dot(M,M)<1.e-18) return false;
    auto Separated=[&](Point K)
    {
        if (Dot(K,K)<1.e-22) return false;
        const auto [L,R]=std::minmax({Dot(K,P.A),Dot(K,P.B),Dot(K,P.C)});
        const auto [U,V]=std::minmax({Dot(K,Q.A),Dot(K,Q.B),Dot(K,Q.C)});
        return R<U || V<L;
    };
    if (Separated(N) || Separated(M)) return false;
    for (auto A:E)
    {
        if (Separated(Cross(A,N))) return false;
        for (auto B:F) if (Separated(Cross(A,B))) return false;
    }
    for (auto B:F) if (Separated(Cross(B,M))) return false;
    return true;
}

}
