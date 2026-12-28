// c++ -std=c++20 -O1 unreal/Tests/RoofCrown.cpp -o /tmp/crown
// /tmp/crown <выгрузка Coachwork с подкаталогами 0..23 до формовки крыши>
#include "../Source/PosadkaBake/Private/P35RoofCrown.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace PosadkaBake;

namespace
{
using Coachwork::V3;
inline V3 P(const FVertex& V) { return {V.Position[0],V.Position[1],V.Position[2]}; }
inline V3 N(const FVertex& V) { return {V.Normal[0],V.Normal[1],V.Normal[2]}; }

void Inspect(const std::filesystem::path& Root,int Id)
{
    const int Source=PosadkaLineup::Cars[Id].Source;
    const std::string Name=Source ? PosadkaFleet::Cabin(Source).Id : "saray";
    std::ifstream In(Root/std::to_string(Id)/(Name+"_0.p35"),std::ios::binary|std::ios::ate);
    assert(In);
    std::vector<std::uint8_t> Bytes(std::size_t(In.tellg()));
    In.seekg(0);
    assert(In.read(reinterpret_cast<char*>(Bytes.data()),Bytes.size()));
    std::vector<FSection> Parts;
    assert(!Parse(Bytes,Parts));
    const auto Old=Parts;
    std::vector<FRefinedSection> Data(Parts.size());
    for (std::size_t J=0;J<Parts.size();++J)
    {
        const auto& S=Parts[J];
        for (unsigned K=0;K<S.NumVertices;++K) Data[J].Vertices.push_back(S.Vertex(K));
        for (unsigned K=0;K<S.NumIndices;++K) Data[J].Indices.push_back(S.IndexAt(K));
    }
    assert(RoofCrown::Apply(Id,0,Parts,Data));
    double Top=0,Peak=0,Move=0;
    int Changed=0,Flips=0;
    for (std::size_t J=0;J<Parts.size();++J)
    {
        const auto& A=Old[J]; const auto& B=Parts[J];
        const bool Paint=A.Material==0 || A.Material==17 || (A.Material>=19 && A.Material<=23);
        assert(A.Material==B.Material && A.NumIndices==B.NumIndices && A.NumVertices==B.NumVertices);
        assert(!std::memcmp(A.Indices,B.Indices,sizeof(std::uint32_t)*A.NumIndices));
        for (unsigned K=0;K<A.NumVertices;++K)
        {
            const auto L=A.Vertex(K),R=B.Vertex(K);
            if (!Paint || Id==8) assert(!std::memcmp(&L,&R,sizeof(L)));
            if (!Paint) continue;
            const auto Before=P(L),After=P(R);
            Top=std::max(Top,Before.Z); Peak=std::max(Peak,After.Z);
            const double D=Before.Z-After.Z;
            assert(D>=0 && D<1.4 && Before.X==After.X && Before.Y==After.Y);
            assert(!std::memcmp(L.UV,R.UV,sizeof(L.UV)) && !std::memcmp(L.Color,R.Color,sizeof(L.Color)));
            if (D>0.)
            {
                assert(std::abs(N(R).Dot(N(R))-1.)<.00001);
                assert(N(L).Dot(N(R))>.90);
                Move=std::max(Move,D);
                Changed+=D>.10;
            }
        }
        if (!Paint) continue;
        for (unsigned K=0;K<A.NumIndices;K+=3)
        {
            const auto Face=[K](const FSection& S)
            {
                const auto X=P(S.Vertex(S.IndexAt(K)));
                return (P(S.Vertex(S.IndexAt(K+1)))-X).Cross(P(S.Vertex(S.IndexAt(K+2)))-X);
            };
            const auto Original=Face(A);
            if (Original.Dot(Original)>1.e-10 && Original.Dot(Face(B))<=0.) ++Flips;
        }
    }
    std::cout<<Id<<" "<<Changed<<" "<<Move*10.<<" "<<(Top-Peak)*10.<<" "<<Flips<<std::endl;
    assert(Flips==0 && Top-Peak<.02);
    assert(Id==8 ? !Changed : Changed>30);
}
}
int main(int Argc,char** Argv)
{
    if (Argc!=2) return 2;
    std::cout<<"model moved_over_1mm max_mm height_delta_mm folds\n";
    for (int I=0;I<PosadkaLineup::Count;++I) Inspect(Argv[1],I);
}
