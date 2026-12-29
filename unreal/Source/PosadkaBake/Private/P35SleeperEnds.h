// Харовская. Шпалы в MI76 после KharovskStation::Prepare, сантиметры detail_39.
// Неподтверждённые в натуре размеры подошвы и фаски описаны в отчёте.
#pragma once

#include "P35Mesh.h"
#include <string_view>
#include <utility>

namespace PosadkaBake::SleeperEnds
{
struct Storage
{
    std::vector<FVertex> Vertices;
    std::vector<uint32_t> Indices;
};

inline constexpr uint32_t First=308, Count=1754;
inline constexpr float Bevel=1.4f, Depth=20.f;

// Три прежние грани сохраняют индексы. В плане размеры остаются 260 × 24 см.
// Верх укорачивается только под фаску, подошва уходит под MI75.
inline void Finish(Storage& Out,uint32_t Id,uint32_t Start=First)
{
    auto& V=Out.Vertices;
    auto& I=Out.Indices;
    const uint32_t Base=Start+Id*12;
    auto Point=[&](uint32_t J)->FVertex&{ return V[Base+J]; };
    const float X=(Point(0).Position[0]-Point(1).Position[0])/260.f;
    const float Y=(Point(0).Position[1]-Point(1).Position[1])/260.f;
    const float Z=Point(8).Position[2];

    // MI76 содержит восемь полос. На каждой шпале волокна идут вдоль неё.
    // Сместить начало выборки, сохранив плотность боковин и избегая швов досок.
    const uint32_t Key=0x9e3779b9u*(Id+1u);
    const float U=float(Key>>16)/65536.f;
    const float T=float((Key>>12)&7u)*.125f+.008f;
    constexpr float ScaleV=.109f/24.f;
    constexpr float ScaleU=1.f/300.f;
    const uint32_t Corner=uint32_t(V.size());
    for(uint32_t J=0;J<4;++J)
    {
        // Основание, торец скоса и его верх с общей привязкой на боковине.
        const uint32_t A=J+(J>=2 ? 2u : 0u);
        const uint32_t B=A+(J%2 ? 1u : 3u);
        auto& Foot=Point(A);
        auto& Top=Point(B);
        const float Dir=(J==0 || J==3) ? 1.f : -1.f;
        Foot.Position[2]=Z-Depth;
        Foot.UV[0]=U+(Dir>0 ? 0.f : 260.f*ScaleU);
        Foot.UV[1]=T+Depth*ScaleV;
        FVertex Edge=Foot;
        Edge.Position[2]=Z-Bevel;
        Edge.UV[1]=T+Bevel*ScaleV;
        Top.Position[0]-=Dir*Bevel*X;
        Top.Position[1]-=Dir*Bevel*Y;
        Top.UV[0]=Foot.UV[0]+Dir*Bevel*ScaleU;
        Top.UV[1]=T;
        // Низ боковин темнее у щебня.
        for(unsigned D=0;D<3;++D) Foot.Color[D]=uint8_t(Foot.Color[D]*3u/4u);
        V.push_back(Edge);
        if(J%2) I.insert(I.end(),{Base+A,Corner+J,Base+B});
        else I.insert(I.end(),{Base+A,Base+B,Corner+J});
    }
    const uint32_t Rim[]={6,3,2,7};
    for(uint32_t J=0;J<4;++J)
    {
        auto& Top=Point(8+J);
        const auto& Side=Point(Rim[J]);
        for(unsigned D=0;D<3;++D) Top.Position[D]=Side.Position[D];
        Top.UV[0]=Side.UV[0];
        Top.UV[1]=T+(J==1 || J==2 ? .109f : 0.f);
    }
    for(unsigned End=0;End<2;++End)
    {
        const float Dir=End ? -1.f : 1.f;
        const float S=U+float(End)*.31f;
        const auto L=End ? 1u : 3u,R=End ? 2u : 0u;
        const auto Quad=[&](FVertex A,FVertex B,FVertex C,FVertex D,bool Slope)
        {
            const uint32_t F=uint32_t(V.size());
            const float H=Slope ? .70710678f : 1.f;
            const float Offset=Slope ? 0.f : Bevel*.41421356f;
            for(FVertex P:{A,B,C,D})
            {
                P.Normal[0]=Dir*X*H;
                P.Normal[1]=Dir*Y*H;
                P.Normal[2]=Slope ? H : 0.f;
                const auto K=V.size()-F;
                P.UV[0]=S+(K==1 || K==2 ? 24.f*ScaleU : 0.f);
                const float Drop=Z-P.Position[2];
                P.UV[1]=T+(Slope ? Drop*1.41421356f : Drop+Offset)*ScaleV;
                V.push_back(P);
            }
            I.insert(I.end(),{F,F+1,F+2,F,F+2,F+3});
        };
        Quad(Point(End ? 1 : 5),Point(End ? 4 : 0),V[Corner+R],V[Corner+L],false);
        Quad(V[Corner+L],V[Corner+R],Point(End ? 7 : 3),Point(End ? 2 : 6),true);
    }
}

inline bool Prepare(std::string_view Name,std::vector<FSection>& Sections,Storage& Out)
{
    if(Name!="detail_39" || Sections.size()!=26 || Sections[2].Material!=1 ||
       Sections[2].NumVertices!=90026 || Sections[1].Material!=66 ||
       Sections[1].NumVertices!=23648 || Sections[1].NumIndices!=43578) return false;
    auto& S=Sections[4];
    if(S.Material!=76 || S.NumVertices!=22176 || S.NumIndices!=33264 || !S.Vertices || !S.Indices) return false;
    uint64_t Hash=14695981039346656037ULL;
    for(uint8_t B:std::span(S.Vertices,S.NumVertices*sizeof(FVertex))) Hash=(Hash^B)*1099511628211ULL;
    for(uint8_t B:std::span(S.Indices,S.NumIndices*sizeof(uint32_t))) Hash=(Hash^B)*1099511628211ULL;
    if(Hash!=0x36f81022dd6b3349ULL) return false;
    Storage Work;
    Work.Vertices.reserve(S.NumVertices+20u*Count);
    Work.Indices.reserve(S.NumIndices+36u*Count);
    for(uint32_t J=0;J<S.NumVertices;++J) Work.Vertices.push_back(S.Vertex(J));
    for(uint32_t J=0;J<S.NumIndices;++J) Work.Indices.push_back(S.IndexAt(J));
    for(uint32_t J=0;J<Count;++J) Finish(Work,J);
    Out=std::move(Work);
    S={76,uint32_t(Out.Vertices.size()),uint32_t(Out.Indices.size()),
       reinterpret_cast<const uint8_t*>(Out.Vertices.data()),reinterpret_cast<const uint8_t*>(Out.Indices.data())};
    return true;
}
}
