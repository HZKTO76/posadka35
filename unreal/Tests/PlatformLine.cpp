// Integrate the exact station pair and validate the emitted sections against isolated tests.
#include "P35Platform.h"
#include "P35RailSection.h"
#include "P35SleeperEnds.h"
#include "P35StreetLamps.h"
#include "StadiumIO.h"

using namespace StadiumTests;
int main(int Argc,char** Argv)
{
    Check(Argc==5 || Argc==6);
    const fs::path Raw(Argv[1]),Deck(Argv[2]),Rails(Argv[3]),Out(Argv[4]);
    for(const auto& P:{Raw,Deck,Rails}) Check(fs::weakly_canonical(P)!=fs::weakly_canonical(Out));
    const auto Solid=Load(Raw/"city_39.p35"),Detail=Load(Raw/"detail_39.p35");
    for(const std::string Name:{"city_39","detail_39"})
    {
        const bool City=Name=="city_39";
        Mesh Parts,PlatformParts,RailParts;
        KharovskStation::Storage Station;
        SleeperEnds::Storage Sleeper;
        RailSection::Storage Track;
        Platform::Storage Surface;
        const auto& Pair=City ? Detail : Solid;
        Check(KharovskStation::Prepare(Name,City ? Solid : Detail,Pair,Parts,Station));
        if(!City) Check(SleeperEnds::Prepare(Name,Parts,Sleeper));
        Check(RailSection::Prepare(Name,Pair,Parts,Track));
        if(City) Check(Platform::Prepare(Name,Parts,Surface));
        const auto Filename=Name+".p35";
        const auto Plan=Load(Deck/Filename),Line=Load(Rails/Filename);
        Check(!Parse(Plan,PlatformParts) && !Parse(Line,RailParts));
        Check(Parts.size()==PlatformParts.size() && RailParts.size()+int(City)==Parts.size());
        const StreetLamps::Layout Layout(Name,Parts);
        KharovskStation::Storage Lit(Parts.size());
        unsigned Count=0;
        for(size_t K=0;K<Parts.size();++K)
        {
            auto& Part=Parts[K];
            Part=Layout.Prepare(Name,Part,Lit[K].V,Lit[K].I);
            const auto& Ref=City && K!=11 ? PlatformParts.at(K) : RailParts.at(K);
            Check(Part.Material==Ref.Material && Part.NumVertices==Ref.NumVertices && Part.NumIndices==Ref.NumIndices);
            Check(!std::memcmp(Part.Vertices,Ref.Vertices,Part.NumVertices*sizeof(FVertex)));
            Check(!std::memcmp(Part.Indices,Ref.Indices,Part.NumIndices*sizeof(uint32_t)));
            Count+=Part.NumIndices/3;
        }
        if(Argc==5) Save(Out/Filename,Parts);
        else
        {
            const auto Bytes=Load(Out/Filename);
            Mesh Expected;
            Check(!Parse(Bytes,Expected) && Parts.size()==Expected.size());
            for(size_t I=0;I<Parts.size();++I)
            {
                const auto& A=Parts[I];const auto& B=Expected[I];
                Check(A.Material==B.Material && A.NumVertices==B.NumVertices && A.NumIndices==B.NumIndices);
                Check(!std::memcmp(A.Vertices,B.Vertices,A.NumVertices*sizeof(FVertex)));
                Check(!std::memcmp(A.Indices,B.Indices,A.NumIndices*sizeof(uint32_t)));
            }
        }
        std::cout<<Name<<" assembled from "<<Parts.size()<<" verified sections, "<<Count<<" triangles\n";
    }
}
