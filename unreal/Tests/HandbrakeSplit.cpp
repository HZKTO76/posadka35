// ./HandbrakeSplit Saved/Fair/3/torp_0.p35 [другие панели, которые должны быть отклонены...]
#include "../Source/PosadkaBake/Private/P35Handbrake.h"
#include <cassert>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>

using namespace PosadkaBake;

static std::vector<uint8_t> Read(const char* Path,std::vector<FSection>& Sections)
{
    std::ifstream File(Path,std::ios::binary);
    if (!File) { std::cerr<<"Cannot open "<<Path<<'\n'; std::exit(2); }
    std::vector<uint8_t> Bytes(std::istreambuf_iterator<char>{File},{});
    if (const char* Error=Parse(Bytes,Sections))
    {
        std::cerr<<Path<<": "<<Error<<'\n';
        std::exit(2);
    }
    return Bytes;
}

static bool Same(const FSection& A,const FSection& B)
{
    return A.Material==B.Material && A.NumVertices==B.NumVertices && A.NumIndices==B.NumIndices &&
        A.Vertices==B.Vertices && A.Indices==B.Indices;
}

static void Reject(std::vector<FSection> Parts,bool Alias=false)
{
    const auto Before=Parts;
    FRefinedSection A{{FVertex{}},{7}},B{{FVertex{}},{9}};
    const auto Left=A.View(1),Right=B.View(1);
    assert(!Handbrake::Split(Parts,A,Alias ? A : B));
    assert(std::equal(Parts.begin(),Parts.end(),Before.begin(),Before.end(),Same));
    assert(Same(A.View(1),Left) && Same(B.View(1),Right));
    const FVertex Empty{};
    assert(A.Indices[0]==7 && B.Indices[0]==9);
    assert(!std::memcmp(&A.Vertices[0],&Empty,sizeof(Empty)) && !std::memcmp(&B.Vertices[0],&Empty,sizeof(Empty)));
}

int main(int Argc,char** Argv)
{
    std::vector<FSection> Parts;
    const auto Bytes=Read(Argc>1 ? Argv[1] : "Saved/Fair/3/torp_0.p35",Parts);
    const auto Before=Parts;
    FRefinedSection Panel,Lever;
    assert(Handbrake::Split(Parts,Panel,Lever));
    assert(Parts.size()==Before.size() && Same(Parts[1],Panel.View(1)));
    for (size_t I=0;I<Parts.size();++I)
        if (I!=1) assert(Same(Parts[I],Before[I]));

    // Побайтно собираем исходную секцию в порядке экспорта, включая швы и цвета.
    const auto S=Before[1],Moving=Lever.View(Parts[1].Material);
    constexpr uint32_t First=92680,Count=419,FirstIndex=118460*3,IndexCount=258*3;
    assert(Moving.Material==1 && Moving.NumVertices==Count && Moving.NumIndices==IndexCount);
    assert(Parts[1].NumVertices+Count==S.NumVertices && Parts[1].NumIndices+IndexCount==S.NumIndices);
    for (uint32_t I=0;I<S.NumVertices;++I)
    {
        const auto A=S.Vertex(I);
        const auto B=I<First ? Parts[1].Vertex(I) :
            I<First+Count ? Moving.Vertex(I-First) : Parts[1].Vertex(I-Count);
        assert(!std::memcmp(&A,&B,sizeof(A)));
    }
    for (uint32_t I=0;I<S.NumIndices;++I)
    {
        if (I>=FirstIndex && I<FirstIndex+IndexCount)
        {
            const auto J=Moving.IndexAt(I-FirstIndex);
            assert(J<Count && J+First==S.IndexAt(I));
        }
        else
        {
            const auto J=Parts[1].IndexAt(I<FirstIndex ? I : I-IndexCount);
            assert(J<Parts[1].NumVertices && (J<First ? J : J+Count)==S.IndexAt(I));
        }
    }

    Reject(Parts); // повторное отделение
    Reject(Before,true);
    Reject({});
    auto Damaged=Before;
    Damaged[1].Material=2;
    Reject(Damaged);
    Damaged[1]=S;
    Damaged[1].NumVertices=First+Count-1;
    Reject(Damaged);
    Damaged[1]=S;
    Damaged[1].NumIndices=FirstIndex+IndexCount-3;
    Reject(Damaged);
    Damaged[1]=S;
    --Damaged[1].NumIndices;
    Reject(Damaged);
    FRefinedSection Copy;
    Copy.Vertices.resize(S.NumVertices);
    Copy.Indices.resize(S.NumIndices);
    std::memcpy(Copy.Vertices.data(),S.Vertices,S.NumVertices*sizeof(FVertex));
    std::memcpy(Copy.Indices.data(),S.Indices,S.NumIndices*sizeof(uint32_t));
    Damaged[1]=Copy.View(1);
    auto Corrupt=[&](auto& Value,auto Bad)
    {
        const auto Good=Value;
        Value=Bad;
        Reject(Damaged);
        Value=Good;
    };
    Corrupt(Copy.Vertices[First].Position[2],60.f);
    Corrupt(Copy.Vertices[First+275].Color[0],19);
    Corrupt(Copy.Vertices[First+276].Position[1],-.3f); // разрыв внутри габаритов
    Corrupt(Copy.Indices[0],First);
    Corrupt(Copy.Indices.back(),S.NumVertices);
    Corrupt(Copy.Indices[FirstIndex],First-1);
    Corrupt(Copy.Indices[FirstIndex],First+275);
    Corrupt(Copy.Indices[FirstIndex],First+9);
    Corrupt(Copy.Indices[FirstIndex+IndexCount-1],First+Count);
    for (int I=2;I<Argc;++I)
    {
        std::vector<FSection> Other;
        const auto Data=Read(Argv[I],Other);
        Reject(Other);
    }
    std::cout<<"torp_0: "<<Moving.NumVertices<<" vertices, "<<Moving.NumIndices/3
             <<" triangles, material "<<Moving.Material<<", round trip and rejection OK\n";
}
