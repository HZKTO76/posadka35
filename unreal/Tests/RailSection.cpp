// Run after SleeperEnds.cpp, before the independent platform finish.
#include "P35RailSection.h"
#include "P35SleeperEnds.h"
#include "P35StreetLamps.h"
#include "StadiumIO.h"

namespace
{
using namespace StadiumTests;
void Same(const FSection& A,const FSection& B)
{
    Check(A.Material==B.Material && A.NumVertices==B.NumVertices && A.NumIndices==B.NumIndices);
    Check(!std::memcmp(A.Vertices,B.Vertices,A.NumVertices*sizeof(FVertex)));
    Check(!std::memcmp(A.Indices,B.Indices,A.NumIndices*sizeof(uint32_t)));
}

void Run(const fs::path& Data,const fs::path& Before,const fs::path& After,bool Verify)
{
    const auto Solid=Load(Data/"city_39.p35"),Detail=Load(Data/"detail_39.p35");
    for(const std::string Name:{"city_39","detail_39"})
    {
        const bool City=Name=="city_39";
        Mesh Parts,Old;
        KharovskStation::Storage Station;
        SleeperEnds::Storage Sleeper;
        const auto& Pair=City ? Detail : Solid;
        Check(KharovskStation::Prepare(Name,City ? Solid : Detail,Pair,Parts,Station));
        if(!City) Check(SleeperEnds::Prepare(Name,Parts,Sleeper));
        const auto Reference=Load(Before/(Name+".p35"));
        Check(!Parse(Reference,Old) && Parts.size()==Old.size());
        RailSection::Storage Store,Again;
        auto Broken=Parts;
        Broken[City ? 11 : 2].NumVertices--;
        Check(!RailSection::Prepare(Name,Pair,Broken,Store));
        Check(!RailSection::Prepare(Name,City ? Solid : Detail,Parts,Store));
        Check(!RailSection::Prepare("city_40",Pair,Parts,Store));
        auto Second=Parts;
        Check(RailSection::Prepare(Name,Pair,Parts,Store));
        Check(!RailSection::Prepare(Name,Pair,Parts,Store));
        Check(RailSection::Prepare(Name,Pair,Second,Again));
        const StreetLamps::Layout Layout(Name,Parts);
        KharovskStation::Storage Lit(Parts.size());
        uint32_t Count=0;
        for(size_t K=0;K<Parts.size();++K)
        {
            Same(Parts[K],Second[K]);
            Parts[K]=Layout.Prepare(Name,Parts[K],Lit[K].V,Lit[K].I);
            const auto& S=Parts[K];
            if(K!=(City ? 11u : 2u)) Same(S,Old[K]);
            else
            {
                Check(!std::memcmp(S.Indices,Old[K].Indices,Old[K].NumIndices*sizeof(uint32_t)));
                std::cout<<Name<<" MI"<<S.Material<<" +"<<S.NumVertices-Old[K].NumVertices
                         <<" vertices +"<<(S.NumIndices-Old[K].NumIndices)/3<<" triangles\n";
            }
            Count+=S.NumIndices/3;
        }
        const auto Path=After/(Name+".p35");
        if(Verify)
        {
            const auto Bytes=Load(Path);
            Mesh Prior;
            Check(!Parse(Bytes,Prior) && Parts.size()==Prior.size());
            for(size_t J=0;J<Parts.size();++J) Same(Prior[J],Parts[J]);
        }
        else Save(Path,Parts);
        std::cout<<Name<<" sections "<<Parts.size()<<" triangles "<<Count<<" fixtures "<<Layout.Lamps.size()<<"\n";
    }
}
}
int main(int argc,char** argv)
{
    if(argc<4 || argc>5) return 1;
    Run(argv[1],argv[2],argv[3],argc==5);
}
