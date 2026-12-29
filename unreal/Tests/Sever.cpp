// From unreal/, C++20. Same order as PosadkaBake on detail_14.
#include "P35Goal.h"
#include "P35Sever.h"
#include "P35StreetLamps.h"
#include "StadiumIO.h"
namespace
{
using namespace StadiumTests;

void Same(const Mesh& A,const Mesh& B)
{
    Check(A.size()==B.size());
    for(size_t I=0;I<A.size();++I)
    {
        const auto& X=A[I];
        const auto& Y=B[I];
        Check(X.Material==Y.Material && X.NumVertices==Y.NumVertices && X.NumIndices==Y.NumIndices);
        Check(!std::memcmp(X.Vertices,Y.Vertices,X.NumVertices*sizeof(FVertex)));
        Check(!std::memcmp(X.Indices,Y.Indices,X.NumIndices*sizeof(uint32_t)));
    }
}

void CheckMetal(const FSection& A,const FSection& B)
{
    Check(A.Material==71 && B.NumVertices==A.NumVertices+1524 && B.NumIndices==A.NumIndices+666*3);
    Check(!std::memcmp(A.Vertices,B.Vertices,A.NumVertices*sizeof(FVertex)) &&
          !std::memcmp(A.Indices,B.Indices,A.NumIndices*sizeof(uint32_t)));
    std::vector<bool> Seen(B.NumVertices-A.NumVertices);
    for(uint32_t I=A.NumIndices;I<B.NumIndices;I+=3)
    {
        FVertex V[3];
        for(uint32_t K=0;K<3;++K)
        {
            const uint32_t Index=B.IndexAt(I+K);
            Check(Index>=A.NumVertices && Index<B.NumVertices);
            Seen[Index-A.NumVertices]=true;
            V[K]=B.Vertex(Index);
        }
        using StreetNormals::Read;
        const auto D=[&](int K){return Read(V[K].Position)-Read(V[0].Position);};
        const auto N=D(2).Cross(D(1));
        Check(N.Length()>.001);
        for(const auto& X:V) Check(N.Unit().Dot(Read(X.Normal))>.999);
        const auto UV=[&](int K,int J){return V[K].UV[J]-V[0].UV[J];};
        Check(std::abs(UV(1,0)*UV(2,1)-UV(1,1)*UV(2,0))>.9);
    }
    Check(std::all_of(Seen.begin(),Seen.end(),[](bool X){return X;}));
}

void Run(const fs::path& Root,const fs::path& Output,bool Verify)
{
    constexpr auto Name="detail_14";
    const auto Source=Root/"detail_14.p35";
    auto Bytes=Load(Source);
    Mesh Original;
    Check(!Parse(Bytes,Original));
    Goal::Storage Frame;
    Mesh Base=Original;
    Check(Goal::Prepare(Name,Bytes,Base,Frame));
    auto Final=Base;
    Sever::Storage Sign;
    Check(Sever::Prepare(Name,Bytes,Final,Sign));
    Check(Base.size()==Final.size());
    for(size_t J=0;J<Final.size();++J)
    {
        const auto& A=Base[J];
        const auto& B=Final[J];
        Check(A.Material==B.Material);
        if(B.Material==71) CheckMetal(A,B);
        else if(B.Material==122)
        {
            Check(A.Indices==B.Indices && A.NumIndices==B.NumIndices && B.NumVertices==4);
            for(uint32_t K=0;K<4;++K)
            {
                auto X=A.Vertex(K),Y=B.Vertex(K);
                X.Position[2]+=363.203125f;
                Check(!std::memcmp(&X,&Y,sizeof(X)));
            }
        }
        else Check(A.Vertices==B.Vertices && A.Indices==B.Indices && A.NumVertices==B.NumVertices && A.NumIndices==B.NumIndices);
    }
    const StreetLamps::Layout Old(Name,Base),New(Name,Final);
    Check(Old.Lamps.size()==New.Lamps.size());
    for(size_t J=0;J<Old.Lamps.size();++J)
    {
        const auto& A=Old.Lamps[J];
        const auto& B=New.Lamps[J];
        Check(A.Housing==B.Housing && A.Lens==B.Lens && (A.Center-B.Center).Length()==0. && (A.Axis-B.Axis).Length()==0.);
    }
    // The generic preparation path must preserve the additional lamp-independent faces.
    std::vector<FVertex> V;
    std::vector<uint32_t> I;
    const auto Prepared=New.Prepare(Name,Final[5],V,I);
    Check(Prepared.NumVertices==Final[5].NumVertices && Prepared.NumIndices==Final[5].NumIndices);
    Check(!std::memcmp(Prepared.Vertices+Base[5].NumVertices*sizeof(FVertex),
                       Final[5].Vertices+Base[5].NumVertices*sizeof(FVertex),1524*sizeof(FVertex)));
    Mesh Copy=Base;
    Sever::Storage Other;
    Check(Sever::Prepare(Name,Bytes,Copy,Other));
    Same(Final,Copy);
    Check(!Sever::Prepare(Name,Bytes,Copy,Other));
    Same(Final,Copy);
    Check(!Sever::Prepare("detail_66",Bytes,Base,Other));
    Check(!Sever::Prepare(Name,{},Base,Other));
    Bytes.at(48)^=1;
    Check(!Sever::Prepare(Name,Bytes,Base,Other));
    Bytes.at(48)^=1;
    auto Bad=Base;
    Bad.pop_back();
    Check(!Sever::Prepare(Name,Bytes,Bad,Other));
    Bad=Base;Bad[5].Vertices=nullptr;
    Check(!Sever::Prepare(Name,Bytes,Bad,Other));
    Bad=Base;Bad[29].NumIndices=3;
    Check(!Sever::Prepare(Name,Bytes,Bad,Other));
    Same(Final,Copy);
    const auto FileName=Output/"detail_14.p35";
    Check(fs::weakly_canonical(Source)!=fs::weakly_canonical(FileName));
    if(Verify)
    {
        const auto Reference=Load(FileName);
        Mesh Expected;
        Check(!Parse(Reference,Expected));
        Same(Expected,Final);
    }
    else Save(FileName,Final);
    std::cout<<"MI122 Z +363.203125 cm, MI71 +1524 vertices, +666 triangles, lamps "
             <<New.Lamps.size()<<". Seven rejections, repeat identical.\n";
}
}
int main(int Argc,char** Argv)
{
    Run(Argc>1 ? Argv[1] : "Content/PosadkaData/meshes",Argc>2 ? Argv[2] : "Saved/Sever/After",Argc>3);
}
