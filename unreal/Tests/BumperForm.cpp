// c++ -std=c++20 -O1 unreal/Tests/BumperForm.cpp -o /tmp/BumperForm
// /tmp/BumperForm <root-of-Coachwork-exports>/    (0..23 from a27d51e)
#include "../Source/PosadkaBake/Private/P35BumperForm.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
namespace
{
using namespace PosadkaBake;
using Coachwork::V3;

V3 Pos(FVertex V) { return {V.Position[0],V.Position[1],V.Position[2]}; }
V3 Axis(FVertex V) { return {V.Normal[0],V.Normal[1],V.Normal[2]}; }
V3 Area(FVertex A,FVertex B,FVertex C)
{
    return (Pos(C)-Pos(A)).Cross(Pos(B)-Pos(A));
}

void Inspect(const std::filesystem::path& Root,int Id,int Panel)
{
    const int Source=PosadkaLineup::Cars[Id].Source;
    const std::string Name=Source ? PosadkaFleet::Cabin(Source).Id : "saray";
    std::ifstream In(Root/std::to_string(Id)/(Name+"_"+std::to_string(Panel)+".p35"),std::ios::binary);
    assert(In);
    std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(In),{});
    std::vector<FSection> Original;
    assert(!Parse(Bytes,Original));
    std::vector<FRefinedSection> Mesh(Original.size());
    auto Parts=Original;
    for (std::size_t K=0;K<Parts.size();++K)
    {
        auto& P=Parts[K];
        auto& M=Mesh[K];
        for (unsigned J=0;J<P.NumVertices;++J) M.Vertices.push_back(P.Vertex(J));
        for (unsigned J=0;J<P.NumIndices;++J) M.Indices.push_back(P.IndexAt(J));
        P=M.View(P.Material);
    }
    const auto D=BumperForm::Profile(Id,Panel==2);
    assert(BumperForm::Apply(Id,Panel,Parts,Mesh));
    unsigned Moved=0,Flips=0,NormalErrors=0;
    double Maximum=0.;
    for (std::size_t K=0;K<Parts.size();++K)
    {
        const auto& P=Parts[K];
        const auto& Raw=Original[K];
        assert(P.Material==Raw.Material && P.NumIndices==Raw.NumIndices && P.NumVertices==Raw.NumVertices);
        assert(!std::memcmp(P.Indices,Raw.Indices,P.NumIndices*4));
        for (unsigned I=0;I<P.NumVertices;++I)
        {
            const auto F=P.Vertex(I),V=Raw.Vertex(I);
            assert(!std::memcmp(V.UV,F.UV,sizeof(V.UV)) && !std::memcmp(V.Color,F.Color,sizeof(V.Color)));
            const auto [X,Y,Z]=Pos(V);
            if (std::abs(X)<=D.Seat || std::abs(Y)<=27. || Z>=D.Top ||
                P.Material==2 || P.Material==3 || P.Material==4 || P.Material==5 || P.Material==18)
                assert(!std::memcmp(&V,&F,sizeof(FVertex)));
            const auto Delta=Pos(F)-Pos(V);
            Maximum=std::max(Maximum,std::sqrt(Delta.Dot(Delta)));
            if (Delta.Dot(Delta)>.01) ++Moved;
            assert(std::abs(Axis(F).Dot(Axis(F))-1.)<.001);
            assert(std::abs(F.Position[1])<=std::abs(Y)+.0001 && F.Position[2]==Z);
            auto Mirrored=V;
            Mirrored.Position[1]*=-1.f;
            Mirrored.Normal[1]*=-1.f;
            BumperForm::Form(D,Id,Panel==2,Mirrored);
            if (P.Material==1 || P.Material==0 || P.Material==17 || (P.Material>=19 && P.Material<=23))
            {
                assert(Mirrored.Position[1]==-F.Position[1] && Mirrored.Position[0]==F.Position[0]);
                assert(Mirrored.Normal[1]==-F.Normal[1] && Mirrored.Normal[0]==F.Normal[0]);
            }
        }
        for (unsigned J=0;J<P.NumIndices;J+=3)
        {
            const unsigned A=P.IndexAt(J),B=P.IndexAt(J+1),C=P.IndexAt(J+2);
            const auto Was=Area(Raw.Vertex(A),Raw.Vertex(B),Raw.Vertex(C));
            const auto Now=Area(P.Vertex(A),P.Vertex(B),P.Vertex(C));
            Flips+=Was.Dot(Was)>1.e-10 && Now.Dot(Was)<=0.;
            for (unsigned I:{A,B,C})
                NormalErrors+=Was.Dot(Axis(Raw.Vertex(I)))>1.e-6 && Now.Dot(Axis(P.Vertex(I)))<=0.;
        }
    }
    std::cout<<Id<<" "<<Panel<<" "<<Moved<<" "<<Maximum*10.<<" "<<Flips<<" "<<NormalErrors<<std::endl;
    assert(Moved && Maximum>.25 && Maximum<3. && !Flips && !NormalErrors);
}
}
int main(int argc,char** argv)
{
    assert(argc==2);
    std::cout<<"id panel moved_over_1mm max_mm folds reversed_normals\n";
    for (int Id=0;Id<PosadkaLineup::Count;++Id)
        for (int Panel:{2,3}) Inspect(argv[1],Id,Panel);
}
