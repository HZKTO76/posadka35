// Молодёжная. Узел 207 в конце дороги 229, участок city_95.
// В исходном MI63 торцевой диск перекрывает последнюю полосу и висит
// над землёй на 5,5 см. Сохраняем точный общий контур в плане и ось.
// Метры UE в документации, здесь координаты плитки в сантиметрах.
#pragma once
#include "P35Porches.h"
#include <array>

namespace PosadkaBake::NorthEnd
{
struct Storage
{
    Porches::Storage Base;
    Molodezhnaya::Buffer Road;
};

inline bool Shape(const FSection& S,Molodezhnaya::Buffer& Out)
{
    if(S.Material!=63 || S.NumVertices!=1861 || S.NumIndices!=1728*3) return false;
    // К кольцу в MI63 относятся только грани 1706..1719. Данные уже
    // проверены по обеим полным контрольным суммам в Porches::Prepare.
    for(uint32_t K=0;K<14;++K)
    {
        const uint32_t J=(1706+K)*3;
        if(S.IndexAt(J)!=1843 || S.IndexAt(J+1)!=1844+K || S.IndexAt(J+2)!=1844+(K+1)%14)
            return false;
    }
    auto& V=Out.Vertices;
    auto& I=Out.Indices;
    V.resize(1864);
    std::memcpy(V.data(),S.Vertices,S.NumVertices*sizeof(FVertex));
    I.resize(1698*3);
    std::memcpy(I.data(),S.Indices,I.size()*sizeof(uint32_t));
    // На торце Z в исходном экспорте уже учитывает уклон соседних
    // плиток city_95 и city_228. Из отметки кольца вычитаем 55 мм,
    // затем заглубляем внешние рёбра на 1,5 мм против погрешности
    // линейной интерполяции между узлами треугольников MI78.
    constexpr double Embed=.15;
    const auto Mix=[](FVertex A,FVertex B,double T)
    {
        for(int J=0;J<3;++J) A.Position[J]=float(A.Position[J]+T*(B.Position[J]-A.Position[J]));
        for(int J=0;J<2;++J) A.UV[J]=float(A.UV[J]+T*(B.UV[J]-A.UV[J]));
        return A;
    };
    // Пересечения неизменённых рёбер полосы и контура диска в XY.
    const auto Cross=[&](uint32_t K,uint32_t A,uint32_t B,uint32_t C,uint32_t D,bool ByRim)
    {
        const auto P=S.Vertex(A),Q=S.Vertex(B),R=S.Vertex(C),T=S.Vertex(D);
        const auto* X=P.Position;
        const auto* Y=Q.Position;
        const auto* U=R.Position;
        const auto* W=T.Position;
        const double DX=Y[0]-X[0],DY=Y[1]-X[1],EX=W[0]-U[0],EY=W[1]-U[1];
        const double Det=DX*EY-DY*EX;
        if(std::abs(Det)<1.) return false;
        const double F=((U[0]-X[0])*EY-(U[1]-X[1])*EX)/Det;
        const double G=((U[0]-X[0])*DY-(U[1]-X[1])*DX)/Det;
        if(G<=0. || G>=1. || (!ByRim && (F<=0. || F>=1.))) return false;
        V[K]=ByRim ? Mix(R,T,G) : Mix(P,Q,F);
        V[K].Position[2]-=float((ByRim ? 5.5 : 0.)+Embed);
        return true;
    };
    if(!Cross(1862,1833,1835,1847,1848,false) || !Cross(1863,1841,1842,1853,1852,false) ||
       !Cross(1835,1835,1842,1846,1847,true) || !Cross(1842,1835,1842,1853,1854,true)) return false;
    // Старые индексы внутри диска переиспользованы под кольцо наката.
    // Сохраняем 2,8 м, +70 мм над грунтом и +100 мм по оси подхода.
    constexpr std::array<uint32_t,9> Rim{1835,1846,1845,1844,1857,1856,1855,1854,1842};
    constexpr std::array<uint32_t,9> Inner{1836,1843,1848,1849,1850,1851,1852,1861,1840};
    for(uint32_t K:{1847u,1853u}) V[K].Position[2]-=float(5.5+Embed);
    for(size_t J=1;J+1<Rim.size();++J)
    {
        auto& B=V[Rim[J]];
        const auto& A=V[1838];
        const double D=std::hypot(B.Position[0]-A.Position[0],B.Position[1]-A.Position[1]);
        if(D<435. || D>436.) return false;
        const double T=280./D;
        auto& W=V[Inner[J]];
        W=Mix(A,B,T);
        W.Position[2]+=float(7.-10.*(1.-T)-5.5*T);
        B.Position[2]-=float(5.5+Embed);
    }
    // От последней поперечины до общей оси торца. Не меняем
    // внутренние треугольники полосы, передние границы совмещены.
    I.insert(I.end(),{
        1833,1834,1862, 1834,1836,1862, 1862,1836,1847, 1847,1836,1835,
        1834,1837,1836, 1837,1838,1836, 1837,1839,1838, 1839,1840,1838,
        1839,1841,1863, 1839,1863,1840, 1863,1853,1840, 1853,1842,1840});
    for(size_t J=1;J<Rim.size();++J)
    {
        const auto A=Inner[J-1],B=Inner[J],C=Rim[J-1],D=Rim[J];
        I.insert(I.end(),{1838,B,A, A,B,C, B,D,C});
    }
    // Нормали по площади. Начальная поперечина сохраняет в точности
    // прежние XYZ, RGB, UV и нормали в стыке с предыдущей секцией.
    const auto Mutable=[](uint32_t K)
    {
        return K==1835 || K==1836 || K==1838 || K==1840 || (K>=1842 && K<=1857) || K>=1861;
    };
    for(uint32_t K=1835;K<V.size();++K) if(Mutable(K))
        for(auto& N:V[K].Normal) N=0.f;
    for(size_t J=1698*3;J<I.size();J+=3)
    {
        const auto* A=V[I[J]].Position;
        const auto* B=V[I[J+1]].Position;
        const auto* C=V[I[J+2]].Position;
        for(int D=0;D<3;++D)
        {
            const int U=(D+1)%3,W=(D+2)%3;
            const float N=(C[U]-A[U])*(B[W]-A[W])-(C[W]-A[W])*(B[U]-A[U]);
            if(D==2 && !(N>0.f)) return false;
            for(size_t T=J;T<J+3;++T)
                if(Mutable(I[T])) V[I[T]].Normal[D]+=N;
        }
    }
    for(uint32_t K=1835;K<V.size();++K) if(Mutable(K))
    {
        auto& N=V[K].Normal;
        const float Size=std::sqrt(N[0]*N[0]+N[1]*N[1]+N[2]*N[2]);
        if(!(Size>0.f)) return false;
        for(auto& X:N) X/=Size;
    }
    // Восемь завершающих граней находятся в других частях плитки.
    for(uint32_t J=1720*3;J<S.NumIndices;++J) I.push_back(S.IndexAt(J));
    return true;
}

inline bool Prepare(std::string_view Name,std::span<const uint8_t> Bytes,std::span<const uint8_t> Other,
                    std::vector<FSection>& Sections,Storage& Result)
{
    if(Name!="city_95") return false;
    Storage Data;
    std::vector<FSection> Parts;
    if(!Porches::Prepare(Name,Bytes,Other,Parts,Data.Base)) return false;
    const auto Slot=std::find_if(Parts.begin(),Parts.end(),[](auto S){return S.Material==63;});
    if(Slot==Parts.end() || !Shape(*Slot,Data.Road)) return false;
    const auto& B=Data.Road;
    *Slot={63,uint32_t(B.Vertices.size()),uint32_t(B.Indices.size()),
          reinterpret_cast<const uint8_t*>(B.Vertices.data()),
          reinterpret_cast<const uint8_t*>(B.Indices.data())};
    Result=std::move(Data);
    Sections=std::move(Parts);
    return true;
}
}
