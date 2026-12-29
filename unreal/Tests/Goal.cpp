// From unreal/, C++20 with PosadkaBake/Private and Posadka35 on include path.
#include "P35Goal.h"
#include "P35StreetLamps.h"
#include "StadiumIO.h"
namespace
{
using namespace StadiumTests;
void Run(const fs::path& Root,const fs::path& Out,const std::string& Name)
{
    const std::string Filename=Name+".p35";
    auto A=Load(Root/Filename);
    Mesh Base;
    Check(!Parse(A,Base));
    Mesh Final=Base;
    Goal::Storage Storage;
    Check(Goal::Prepare(Name,A,Final,Storage));
    const auto Face=Name=="detail_14" ? 704u : 192u;
    Check(Final.size()==Base.size());
    const auto Old=StreetLamps::Layout(Name,Base);
    const auto New=StreetLamps::Layout(Name,Final);
    Check(Old.Lamps.size()==New.Lamps.size());
    for(size_t J=0;J<Old.Lamps.size();++J)
    {
        const auto& U=Old.Lamps[J];
        const auto& V=New.Lamps[J];
        Check(U.Housing==V.Housing && U.Lens==V.Lens && (U.Center-V.Center).Length()==0. &&
              (U.Axis-V.Axis).Length()==0.);
    }
    for(size_t J=0;J<Base.size();++J)
    {
        const auto& B=Base[J];
        const auto& C=Final[J];
        Check(B.Material==C.Material);
        if(B.Material!=66)
        {
            Check(B.Vertices==C.Vertices && B.Indices==C.Indices);
            continue;
        }
        const uint32_t Start=2*Face;
        Check(C.NumVertices>B.NumVertices && C.NumIndices>B.NumIndices);
        Check(!std::memcmp(B.Vertices,C.Vertices,Start*sizeof(FVertex)));
        Check(!std::memcmp(B.Vertices+(Start+72)*sizeof(FVertex),C.Vertices+(Start+72)*sizeof(FVertex),
                           (B.NumVertices-Start-72)*sizeof(FVertex)));
        Check(!std::memcmp(B.Indices,C.Indices,Face*3*sizeof(uint32_t)));
        Check(!std::memcmp(B.Indices+(Face+36)*3*sizeof(uint32_t),C.Indices+(Face+36)*3*sizeof(uint32_t),
                           (B.NumIndices-(Face+36)*3)*sizeof(uint32_t)));
        // Check the actual subsequent MI66 pass, after replacement of street fixtures.
        std::vector<FVertex> V0,V1;
        std::vector<uint32_t> I0,I1;
        const auto Before=Old.Prepare(Name,B,V0,I0);
        const auto After=New.Prepare(Name,C,V1,I1);
        Check(After.NumVertices-Before.NumVertices==C.NumVertices-B.NumVertices);
        Check(After.NumIndices-Before.NumIndices==C.NumIndices-B.NumIndices);
        uint32_t First=Face*3;
        for(const auto& L:Old.Lamps)
        {
            Check(L.Housing+58<=Face || L.Housing>=Face+36);
            if(L.Housing<Face) First-=58*3;
        }
        const auto Tail=B.NumIndices-uint32_t(Old.Lamps.size())*58*3;
        const auto Added=C.NumIndices-B.NumIndices;
        for(uint32_t K=0;K<Before.NumIndices;++K)
        {
            if(K>=First && K<First+108) continue;
            const auto X=Before.Vertex(Before.IndexAt(K));
            const auto Y=After.Vertex(After.IndexAt(K+(K>=Tail ? Added : 0u)));
            Check(std::memcmp(&X,&Y,sizeof(X))==0);
        }
        std::cout<<Name<<" MI66 "<<B.NumVertices<<'/'<<B.NumIndices/3<<" -> "<<C.NumVertices<<'/'
                 <<C.NumIndices/3<<", lamps "<<New.Lamps.size()<<", outside corners "<<Before.NumIndices-108<<'\n';
    }
    Goal::Storage Again;
    Mesh Duplicate=Base;
    Check(Goal::Prepare(Name,A,Duplicate,Again));
    Check(Again.Indices==Storage.Indices && Storage.Vertices.size()==Again.Vertices.size() &&
          !std::memcmp(Again.Vertices.data(),Storage.Vertices.data(),Again.Vertices.size()*sizeof(FVertex)));
    Check(!Goal::Prepare(Name,A,Final,Again));
    auto Bad=Base;
    Check(!Goal::Prepare("detail_5",A,Bad,Again));
    Check(!Goal::Prepare(Name=="detail_14" ? "detail_66" : "detail_14",A,Bad,Again));
    Check(!Goal::Prepare(Name,{},Bad,Again));
    Bad.push_back(Bad.back());
    Check(!Goal::Prepare(Name,A,Bad,Again));
    Bad=Base;
    Bad.front().Vertices=nullptr;
    Check(!Goal::Prepare(Name,A,Bad,Again));
    Bad=Base;
    A.back()^=1;
    Check(!Goal::Prepare(Name,A,Bad,Again));
    A.back()^=1;
    Check(fs::weakly_canonical(Out/Filename)!=fs::weakly_canonical(Root/Filename));
    Save(Out/Filename,Final);
    std::cout<<"Seven invalid inputs rejected. Repeat byte-identical.\n";
}
}

int main(int Argc,char** Argv)
{
    for(const auto* Name:{"detail_14","detail_66"})
        Run(Argc>1 ? Argv[1] : "Content/PosadkaData/meshes",Argc>2 ? Argv[2] : "Saved/RootGoal/After",Name);
}
