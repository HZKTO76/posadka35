// Standalone regression using the same bake order as the UE commandlet.
#include "P35KharovskStation.h"
#include "P35Platform.h"
#include "P35StreetLamps.h"
#include "StadiumIO.h"

using namespace StadiumTests;
int main(int Argc,char** Argv)
{
    Check(Argc==3 || Argc==4);
    const fs::path Root(Argv[1]),Out(Argv[2]);
    Check(fs::weakly_canonical(Root)!=fs::weakly_canonical(Out));
    const auto City=Load(Root/"city_39.p35"),Detail=Load(Root/"detail_39.p35");
    for(const std::string Name:{"city_39","detail_39"})
    {
        const bool Solid=Name=="city_39";
        KharovskStation::Storage Station;
        Platform::Storage Storage;
        Mesh Parts;
        Check(!Parse(Solid?City:Detail,Parts));
        Check(!Platform::Prepare(Name,Parts,Storage));
        Check(KharovskStation::Prepare(Name,Solid?City:Detail,Solid?Detail:City,Parts,Station));
        if(Solid)
        {
            for(int J=0;J<5;++J)
            {
                auto Bad=Parts;
                if(J==0) Bad[5].Material=63;
                if(J==1) Bad[3].Vertices=nullptr;
                if(J==2) Bad[3].NumIndices-=3;
                if(J==3) Bad[5].NumVertices-=4;
                if(J==4) Bad.pop_back();
                Check(!Platform::Prepare(Name,Bad,Storage) && Storage.Deck.I.empty());
            }
            Check(Platform::Prepare(Name,Parts,Storage));
            Check(!Platform::Prepare(Name,Parts,Storage));
            Check(Parts.size()==19 && Parts[18].NumIndices==3024*3 && Parts[18].NumVertices==5828);
        }
        else Check(!Platform::Prepare(Name,Parts,Storage));
        const StreetLamps::Layout Lamps(Name,Parts);
        KharovskStation::Storage Aux(Parts.size());
        unsigned Count=0;
        for(size_t K=0;K<Parts.size();++K)
        {
            auto& P=Parts[K];
            P=Lamps.Prepare(Name,P,Aux[K].V,Aux[K].I);
            Count+=P.NumIndices/3;
            std::vector<bool> Used(P.NumVertices);
            for(uint32_t I=0;I<P.NumIndices;++I) Used.at(P.IndexAt(I))=true;
            Check(std::all_of(Used.begin(),Used.end(),[](bool U){return U;}));
        }
        std::cout<<Name<<" "<<Parts.size()<<" sections, "<<Count<<" triangles\n";
        const auto Path=Out/(Name+".p35");
        if(Argc==3) Save(Path,Parts);
        else
        {
            const auto Bytes=Load(Path);
            Mesh Ref;
            Check(!Parse(Bytes,Ref) && Ref.size()==Parts.size());
            for(size_t K=0;K<Parts.size();++K)
            {
                const auto& A=Parts[K];const auto& B=Ref[K];
                Check(A.Material==B.Material && A.NumIndices==B.NumIndices && A.NumVertices==B.NumVertices);
                Check(!std::memcmp(A.Vertices,B.Vertices,A.NumVertices*sizeof(FVertex)));
                Check(!std::memcmp(A.Indices,B.Indices,A.NumIndices*sizeof(uint32_t)));
            }
        }
    }
}
