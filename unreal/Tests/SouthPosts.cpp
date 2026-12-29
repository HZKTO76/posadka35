// South of Kharovskaya. Keep the water profile and the street lamp pass
// in both exports. The ground and the rest of the MI71 steel stay fixed.
#include "P35SouthPosts.h"
#include "P35StreetLamps.h"
#include "P35StreamFit.h"
#include "StadiumIO.h"

using namespace StadiumTests;
namespace
{
struct Lighting
{
    std::vector<std::vector<FVertex>> V;
    std::vector<std::vector<uint32_t>> I;
    void Apply(const std::string& Name,Mesh& Parts)
    {
        V.resize(Parts.size());
        I.resize(Parts.size());
        const StreetLamps::Layout Layout(Name,Parts);
        for(size_t K=0;K<Parts.size();++K)
            Parts[K]=Layout.Prepare(Name,Parts[K],V[K],I[K]);
    }
};

void CheckDiff(const FSection& A,const FSection& B,bool Posts)
{
    Check(A.Material==B.Material && A.NumVertices==B.NumVertices && A.NumIndices==B.NumIndices);
    Check(!std::memcmp(A.Indices,B.Indices,A.NumIndices*sizeof(uint32_t)));
    unsigned Count[2]={};
    for(unsigned K=0;K<A.NumVertices;++K)
    {
        auto P=A.Vertex(K);
        const auto Q=B.Vertex(K);
        if(P.Position[2]!=Q.Position[2])
        {
            Check(Posts && (K%72)>=24 && (K%72)<48 && (K/72==0 || K/72==4));
            P.Position[2]-=K<72 ? 72.f : 8.f;
            ++Count[K>=72];
        }
        Check(!std::memcmp(&P,&Q,sizeof(P)));
    }
    Check(Count[0]==Count[1] && Count[0]==(Posts ? 12u : 0u));
}

void Export(const fs::path& Path,const Mesh& Parts,bool Verify)
{
    if(!Verify) Save(Path,Parts);
    const auto Bytes=Load(Path);
    Mesh Expected;
    Check(!Parse(Bytes,Expected) && Expected.size()==Parts.size());
    for(size_t I=0;I<Parts.size();++I) CheckDiff(Expected[I],Parts[I],false);
}

void Trial(const fs::path& Raw,const fs::path& Out,const std::string& Name,bool Verify)
{
    const auto Data=Load(Raw/(Name+".p35"));
    const bool Detail=Name=="detail_40";
    Mesh A;
    Check(!Parse(Data,A) && A.size()==8);
    StreamFit::Storage Stream;
    if(Detail) Check(StreamFit::Prepare(Name,A,Stream));
    auto B=A;
    SouthPosts::Storage Posts;
    Check(!SouthPosts::Prepare("detail_39",B,Posts));
    Check(!SouthPosts::Prepare("city_40",B,Posts));
    if(Detail)
    {
        for(int J=0;J<8;++J)
        {
            auto Bad=B;
            auto& S=Bad[2];
            File V(S.Vertices,S.Vertices+sizeof(FVertex)*S.NumVertices);
            File I(S.Indices,S.Indices+sizeof(uint32_t)*S.NumIndices);
            if(J==0) S.Material++;
            if(J==1) S.NumVertices--;
            if(J==2) S.NumIndices-=3;
            if(J==3) S.Vertices=nullptr;
            if(J==4) S.Indices=nullptr;
            if(J==5) { V[sizeof(FVertex)*24]^=1; S.Vertices=V.data(); }
            if(J==6) { I[0]^=1; S.Indices=I.data(); }
            if(J==7) Bad.pop_back();
            Check(!SouthPosts::Prepare(Name,Bad,Posts) && Posts.V.empty());
        }
        Check(SouthPosts::Prepare(Name,B,Posts));
        Check(!SouthPosts::Prepare(Name,B,Posts));
    }
    Lighting Pre,Post;
    Pre.Apply(Name,A);
    Post.Apply(Name,B);
    unsigned Count=0;
    for(size_t K=0;K<A.size();++K)
    {
        CheckDiff(A[K],B[K],Detail && K==2);
        Count+=A[K].NumIndices/3;
    }
    Export(Out/"Before"/(Name+".p35"),A,Verify);
    Export(Out/"Posts"/(Name+".p35"),B,Verify);
    std::cout<<Name<<" sections "<<A.size()<<" triangles "<<Count<<" -> "<<Count
             <<" changed Z "<<(Detail ? 24 : 0)<<"\n";
}
}
int main(int Argc,char** Argv)
{
    Check(Argc==3 || Argc==4);
    const fs::path Raw(Argv[1]),Out(Argv[2]);
    for(const auto& Path:{Out,Out/"Before",Out/"Posts"})
        Check(fs::weakly_canonical(Raw)!=fs::weakly_canonical(Path));
    for(const std::string Tile:{"city_40","detail_40"}) Trial(Raw,Out,Tile,Argc==4);
}
