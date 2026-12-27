// c++ -std=c++20 -O2 unreal/Tests/Vintage.cpp -o Vintage
// Тот же порядок стадий, что в командлете. Без выгрузки дополнительных мешей.
#include "../Source/PosadkaBake/Private/P35Samara.h"
#include "../Source/PosadkaBake/Private/P35FactoryBrake.h"
#include "../Source/PosadkaBake/Private/P35Steering.h"
#include "../Source/PosadkaBake/Private/P35Arch.h"
#include "../Source/PosadkaBake/Private/P35RoofRack.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>

namespace
{
using namespace PosadkaBake;
namespace fs=std::filesystem;
using Vertices=std::vector<FRefinedSection>;
struct Source
{
    std::vector<std::uint8_t> Bytes;
    std::vector<FSection> Parts;
    explicit Source(const fs::path& Path)
    {
        std::ifstream File(Path,std::ios::binary);
        assert(File);
        Bytes.assign(std::istreambuf_iterator<char>(File),{});
        assert(!Parse(Bytes,Parts));
    }
};

void Inspect(const fs::path& Data,int Id,int Panel,bool Traffic,int Donor=4)
{
    const int Base=Id==12 || Id==8 ? 2 : Id==16 ? 3 : Id>=13 ? Donor : 1;
    const std::string Key=Base==2 ? "klin" : Base==3 ? "torp" : Base==4 ? "partner" :
        Base==5 ? "granit" : Base==6 ? "dps" : "klassik";
    const std::string Name=Panel<0 ? Key : Key+"_"+std::to_string(Panel);
    Source Body(Data/(Panel<0 ? "meshes" : "panels")/(Name+".p35"));
    auto& P=Body.Parts;
    std::vector<std::uint8_t> Trim;
    FRefinedSection Chassis,Rack,Arches;
    std::array<FRefinedSection,4> Hubs;
    if (Panel<0)
    {
        const Source Steering(Data/"meshes"/"saray_steering.p35");
        assert(SplitSteering(Base,P,Steering.Parts,Trim));
    }
    else if (Panel==0)
    {
        if (Base) assert(FactoryBrake::Split(Base,P,Chassis,Hubs));
        else assert(RoofRack::Fit(P,Rack));
    }
    std::vector<std::vector<FVertex>> Fitted;
    Coachwork::SeatRails(Base,P,Fitted);
    if (Base) assert(Arch::Fit(Base,P,Arches));
    Vertices Storage;
    assert(RefineBody(P,Storage,Traffic ? Refinement::LimitCM : 6.,Arch::Detail(Traffic ? 0 : Base)));
    assert(Coachwork::Dress(Base,Name,P,Storage));
    assert(Coachwork::ShapeBody(Base,Storage));
    Coachwork::MarkGlass(P,Storage);
    assert(Coachwork::Finish(Base,P,Storage));
    if (!(Id==10 || Id==11 ? Vintage::Build(Id,Panel,P,Storage) : Samara::Build(Id,Panel,P,Storage,Donor)))
    {
        std::cerr<<"Build "<<Id<<" panel "<<Panel<<std::endl;
        std::abort();
    }
    assert(P.size()==Storage.size());
    unsigned Lamp=0,Glass=0,Hardware=0;
    for (std::size_t K=0;K<P.size();++K)
    {
        const auto& S=P[K];
        const auto& M=Storage[K];
        assert(S.NumIndices && S.NumVertices && S.NumIndices%3==0);
        assert(S.Vertices==reinterpret_cast<const std::uint8_t*>(M.Vertices.data()));
        assert(S.Indices==reinterpret_cast<const std::uint8_t*>(M.Indices.data()));
        for (const auto& V:M.Vertices)
        {
            const auto Q=Vintage::Point(V);
            assert(std::abs(Q.X)<224 && std::abs(Q.Y)<115 && Q.Z<(Donor==6 ? 168 : 157) && Q.Z>-5);
            const auto* N=V.Normal;
            const auto D=std::hypot(N[0],N[1],N[2]);
            assert(std::abs(D-1.)<1.e-4 || D<1.e-6);
            if ((Id==12 || Id==8) && (Panel==12 || Panel==13) && S.Material==1) assert(!Samara::RearHandle(V));
            if (Q.X<175.) continue;
            if (S.Material==3) ++Lamp;
            if (S.Material==5) ++Glass;
            if (S.Material==1) ++Hardware;
            if (Panel==5 || Panel==6) assert((Panel==5 ? -1 : 1)*Q.Y>20.);
        }
        for (unsigned J=0;J<S.NumIndices;J+=3)
        {
            const auto& A=M.Vertices.at(M.Indices[J]);
            const auto& B=M.Vertices.at(M.Indices[J+1]);
            const auto& C=M.Vertices.at(M.Indices[J+2]);
            if (Panel<5 || Panel>7) continue;
            const auto Face=(Vintage::Point(B)-Vintage::Point(A)).Cross(Vintage::Point(C)-Vintage::Point(A));
            for (const auto* N:{A.Normal,B.Normal,C.Normal})
                assert(Face.Dot({N[0],N[1],N[2]})<0.);
        }
    }
    if (Panel==5 || Panel==6 || Panel<0) assert(Lamp>=30 && Glass>=30 && Hardware>=100);
    if (Panel==7) assert(Hardware>=300);
}
}

int main(int Argc,char** Argv)
{
    const fs::path Root=Argc>1 ? Argv[1] : "unreal/Content/PosadkaData";
    for (int Donor:{5,6})
    {
        for (int I=-1;I<15;++I) Inspect(Root,14,I,false,Donor);
        std::cout<<"2110 donor "<<Donor<<": 15 panels and drive"<<std::endl;
    }
    for (int Id:{8,10,11,12,13,14,15,16})
    {
        for (bool Traffic:{true,false}) Inspect(Root,Id,-1,Traffic);
        for (int I=0;I<15;++I) Inspect(Root,Id,I,false);
        std::cout<<"Vintage "<<Id<<": 15 panels"<<", drive and traffic"<<std::endl;
    }
}
