// Replay the actual station order from the raw pair. The independent stages
// must produce the same bytes, including post-bake lamp and normal processing.
#include "P35StationTruss.h"
#include "P35RailSection.h"
#include "P35SleeperEnds.h"
#include "P35StreetLamps.h"
#include "P35ForecourtWest.h"
#include "P35TownDoor.h"
#include "P35Awning.h"
#include "StadiumIO.h"
using namespace StadiumTests;

int main(int Argc,char** Argv)
{
    Check(Argc==3 || (Argc==4 && std::string_view(Argv[3])=="awning"));
    const fs::path Raw(Argv[1]),After(Argv[2]);
    const auto City=Load(Raw/"city_39.p35"),Detail=Load(Raw/"detail_39.p35");
    for(const std::string Name:{"city_39","detail_39"})
    {
        const bool Solid=Name=="city_39";
        const auto& Other=Solid ? Detail : City;
        const auto Verified=Load(After/(Name+".p35"));
        Mesh Control,Parts;
        KharovskStation::Storage Station;
        SleeperEnds::Storage Ends;
        RailSection::Storage Track;
        Catenary::Storage Wire;
        Platform::Storage Deck;
        Platform::Part Entry;
        ForecourtWest::Storage Corner;
        Check(!Parse(Verified,Control));
        Check(KharovskStation::Prepare(Name,Solid ? City : Detail,Other,Parts,Station));
        if(!Solid) Check(SleeperEnds::Prepare(Name,Parts,Ends));
        Check(RailSection::Prepare(Name,Other,Parts,Track));
        if(Solid) Check(Platform::Prepare(Name,Parts,Deck));
        Check(Forecourt::Prepare(Name,City,Parts,Entry));
        if(Solid)
        {
            Check(ForecourtWest::Prepare(Name,Parts,Corner));
        }
        else
        {
            Check(Catenary::Prepare(Name,Parts,Wire));
            Check(StationTruss::Prepare(Name,Parts,Wire));
        }
        const StreetLamps::Layout Layout(Name,Parts);
        KharovskStation::Storage Lit(Parts.size());
        Check(Parts.size()==Control.size());
        unsigned Total=0;
        for(unsigned K=0;K<Parts.size();++K)
        {
            auto A=Layout.Prepare(Name,Parts[K],Lit[K].V,Lit[K].I);
            Platform::Part Door,Canopy;
            if(Solid) Check(TownDoor::Prepare(Name,Parts,K,A,Door));
            if(Solid && Argc==4) Check(Awning::Prepare(Name,Parts,K,A,Canopy));
            const auto& B=Control[K];
            Check(A.Material==B.Material && A.NumVertices==B.NumVertices && A.NumIndices==B.NumIndices);
            Check(!std::memcmp(A.Vertices,B.Vertices,A.NumVertices*sizeof(FVertex)));
            Check(!std::memcmp(A.Indices,B.Indices,A.NumIndices*sizeof(uint32_t)));
            Total+=A.NumIndices/3;
        }
        std::cout<<Name<<" matched "<<Total<<" triangles across "<<Parts.size()<<" sections"<<std::endl;
    }
}
