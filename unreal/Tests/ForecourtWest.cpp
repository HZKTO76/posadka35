// Input and output are export directories. Optional fourth argument checks
// a candidate against an existing independent export without writing to it.
#include "P35ForecourtWest.h"
#include "StadiumIO.h"
using namespace StadiumTests;

int main(int Argc,char** Argv)
{
    Check(Argc==3 || Argc==4);
    const fs::path Input=fs::path(Argv[1])/"city_39.p35";
    const fs::path Output=fs::path(Argv[2])/"city_39.p35";
    Check(fs::weakly_canonical(Input)!=fs::weakly_canonical(Output));
    const auto Bytes=Load(Input);
    Mesh Parts;
    Check(!Parse(Bytes,Parts));
    const auto Old=Parts;
    ForecourtWest::Storage Storage;
    constexpr auto Tile="city_39";
    Check(!ForecourtWest::Prepare("detail_39",Parts,Storage));
    Check(!ForecourtWest::Prepare("city_40",Parts,Storage));
    auto Broken=Parts;
    Broken[0].Vertices=nullptr;
    Check(!ForecourtWest::Prepare(Tile,Broken,Storage));
    Broken=Parts;
    Broken.pop_back();
    Check(!ForecourtWest::Prepare(Tile,Broken,Storage));
    Broken=Parts;
    Broken[0].NumIndices-=3;
    Check(!ForecourtWest::Prepare(Tile,Broken,Storage));
    auto Test=Bytes;
    Check(!Parse(Test,Broken));
    const auto Location=Broken[0].Vertices-Test.data()+2483*sizeof(FVertex);
    Test[Location]^=1;
    Check(!ForecourtWest::Prepare(Tile,Broken,Storage));
    Test[Location]^=1;
    Test[Broken[0].Indices-Test.data()]^=1;
    Check(!ForecourtWest::Prepare(Tile,Broken,Storage));
    Check(Storage.V.empty() && Storage.I.empty());
    Check(ForecourtWest::Prepare(Tile,Parts,Storage));
    Check(!ForecourtWest::Prepare(Tile,Parts,Storage));
    const auto& S=Parts[0];
    unsigned Lower=0,Change=0;
    for(unsigned J=0;J<S.NumVertices;++J)
    {
        auto A=Old[0].Vertex(J);
        const auto B=S.Vertex(J);
        if(A.Position[2]!=B.Position[2])
        {
            Check(J>=2483 && J<2519);
            ++Lower;
            A.Position[2]-=.6f;
        }
        Check(!std::memcmp(&A,&B,sizeof(A)));
    }
    for(unsigned J=0;J<S.NumIndices;++J)
        if(Old[0].IndexAt(J)!=S.IndexAt(J))
        {
            Check((J/3>=2688 && J/3<2690) || (J/3>=2736 && J/3<2738));
            ++Change;
        }
    Check(Lower==8 && Change==4);
    if(Argc==3) Save(Output,Parts);
    const auto Result=Load(Output);
    Mesh Candidate;
    Check(!Parse(Result,Candidate) && Candidate.size()==Parts.size());
    for(unsigned J=0;J<Parts.size();++J)
    {
        const auto& A=Parts[J];
        const auto& B=Candidate[J];
        Check(A.Material==B.Material && A.NumVertices==B.NumVertices && A.NumIndices==B.NumIndices);
        Check(!std::memcmp(A.Vertices,B.Vertices,A.NumVertices*sizeof(FVertex)) &&
              !std::memcmp(A.Indices,B.Indices,A.NumIndices*sizeof(uint32_t)));
    }
    std::cout<<Lower<<" heights, "<<Change<<" indices, "<<Result.size()<<" bytes\n";
}
