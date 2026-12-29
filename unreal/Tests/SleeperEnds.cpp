// C++20. Export the same station pair before and after the extra MI76 pass.
#include "P35KharovskStation.h"
#include "P35StreetLamps.h"
#include "P35SleeperEnds.h"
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
    Mesh Raw;
    SleeperEnds::Storage Invalid;
    Check(!Parse(Detail,Raw) && !SleeperEnds::Prepare("detail_39",Raw,Invalid));
    for(const std::string Name:{"city_39","detail_39"})
    {
        const bool City=Name=="city_39";
        Mesh Parts,Old;
        KharovskStation::Storage Station;
        Check(KharovskStation::Prepare(Name,City ? Solid : Detail,City ? Detail : Solid,Parts,Station));
        const auto Reference=Load(Before/(Name+".p35"));
        Check(!Parse(Reference,Old) && Parts.size()==Old.size());
        SleeperEnds::Storage Store;
        if(City) Check(!SleeperEnds::Prepare(Name,Parts,Store));
        else
        {
            auto Broken=Parts;
            Broken[4].NumVertices--;
            Check(!SleeperEnds::Prepare(Name,Broken,Store));
            Broken=Parts;
            Broken[4].Indices=nullptr;
            Check(!SleeperEnds::Prepare(Name,Broken,Store));
            Broken=Parts;
            auto Corrupted=Old[4].Vertex(0);
            Corrupted.Color[0]^=1u;
            auto Copy=Reference;
            Mesh Temp;
            Check(!Parse(Copy,Temp));
            const auto Offset=Temp[4].Vertices-Copy.data();
            std::memcpy(Copy.data()+Offset,&Corrupted,sizeof(FVertex));
            Broken[4]=Temp[4];
            Check(!SleeperEnds::Prepare(Name,Broken,Store) && Store.Vertices.empty());
            auto Second=Parts;
            SleeperEnds::Storage Repeat;
            Check(SleeperEnds::Prepare(Name,Parts,Store));
            Check(!SleeperEnds::Prepare(Name,Parts,Store));
            Check(SleeperEnds::Prepare(Name,Second,Repeat));
            Same(Parts[4],Second[4]);
        }
        const StreetLamps::Layout Layout(Name,Parts);
        KharovskStation::Storage Lit(Parts.size());
        uint32_t Count=0;
        for(size_t K=0;K<Parts.size();++K)
        {
            Parts[K]=Layout.Prepare(Name,Parts[K],Lit[K].V,Lit[K].I);
            const auto& S=Parts[K];
            if(City || K!=4) Same(S,Old[K]);
            else
            {
                Check(S.NumVertices==Old[K].NumVertices+35080 && S.NumIndices==Old[K].NumIndices+63144);
                Check(!std::memcmp(S.Indices,Old[K].Indices,Old[K].NumIndices*sizeof(uint32_t)));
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
