// Над тремя дверями кинотеатра. Габариты сняты по MI86 и MI68 из city_4.
// Вызывается только после KharovskLocomotive::Prepare на detail_18.
#pragma once
#include "P35SignCase.h"
#include <array>
#include <string_view>

namespace PosadkaBake::Mir
{
using SignCase::Storage;
using SignCase::RGB;
using SignCase::Vec;

struct Case : SignCase::Case
{
    void Build(double W,double H)
    {
        // Узкий фальц сверху и снизу оставляет 6 мм до дверей и козырька.
        // Боковые планки шире, на каждой по три головки крепежа.
        constexpr double Side[]={0,.38,1.64,2.1,2.1,1.55};
        constexpr double Edge[]={0,.2,.4,.4,.4,0};
        constexpr double Depth[]={0,.42,.42,-.15,-5.5,-6.1};
        constexpr RGB Finish[]={{31,35,38},{151,159,164},{93,99,101},{49,55,58},{37,43,48}};
        Loop A=Ring(0,W,H,0);
        for(int I=1;I<6;++I)
        {
            const Loop B=Ring(0,W+Side[I],H+Edge[I],Depth[I]);
            Wrap(A,B,Side[I]-Side[I-1],Depth[I]-Depth[I-1],Finish[I-1]);
            A=B;
        }
        Face(A[0],A[1],A[2],A[3],N*(-1.),{34,38,41});
        for(double S:{-240.,-120.,0.,120.,240.})
            Wrap(Ring(S,2.5,30.,-6.1),Ring(S,2.5,30.,-8.),0.,-1.9,{49,55,59});
        for(double Sign:{-1.,1.})
            for(double Y:{-32.,0.,32.}) Cap(Sign*(W+1.01),Y);
    }
};

inline bool Prepare(std::string_view Name,std::vector<FSection>& Sections,Storage& Out)
{
    if(Name!="detail_18" || Sections.size()!=37 ||
       Sections[6].Material!=71 || Sections[6].NumIndices!=60960) return false;
    auto& Metal=Sections[6];
    if(Metal.NumVertices!=35134 || !Metal.Vertices || !Metal.Indices) return false;
    auto& S=Sections[27];
    if(S.Material!=144 || S.NumVertices!=4 || S.NumIndices!=6 || !S.Vertices || !S.Indices) return false;
    uint64_t Hash=14695981039346656037ULL;
    for(uint8_t B:std::span(S.Vertices,4*sizeof(FVertex))) Hash=(Hash^B)*1099511628211ULL;
    for(uint8_t B:std::span(S.Indices,6*sizeof(uint32_t))) Hash=(Hash^B)*1099511628211ULL;
    if(Hash!=0x0c48b89bbbf7db72ULL) return false;
    // Свободно 88 см при высоте щита 86 см. Верх пересекал козырёк на 5 см.
    // Сдвиг на 6 см оставляет по 1 см с обеих сторон.
    Storage Next;
    for(uint32_t I=0;I<Next.Label.size();++I)
    {
        Next.Label[I]=S.Vertex(I);
        Next.Label[I].Position[2]-=6.f;
    }
    Next.Metal.resize(Metal.NumVertices);
    Next.Indices.resize(Metal.NumIndices);
    std::memcpy(Next.Metal.data(),Metal.Vertices,Metal.NumVertices*sizeof(FVertex));
    std::memcpy(Next.Indices.data(),Metal.Indices,Metal.NumIndices*sizeof(uint32_t));
    const auto Point=[&](int I){return StreetNormals::Read(Next.Label[I].Position);};
    const Vec X=Point(2)-Point(0);
    Case{{Next,(Point(0)+Point(3))*.5,X.Unit(),StreetNormals::Read(Next.Label[0].Normal).Unit()}}
        .Build(X.Length()*.5,(Point(0).Z-Point(1).Z)*.5);
    Out=std::move(Next);
    S.Vertices=reinterpret_cast<const uint8_t*>(Out.Label.data());
    Metal={71,uint32_t(Out.Metal.size()),uint32_t(Out.Indices.size()),
        reinterpret_cast<const uint8_t*>(Out.Metal.data()),reinterpret_cast<const uint8_t*>(Out.Indices.data())};
    return true;
}
}
