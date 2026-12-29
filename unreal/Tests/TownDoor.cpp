// Town-side opening, baked in isolation after the forecourt. C++20, no Unreal headers.
#include "P35TownDoor.h"
#include "StadiumIO.h"
using namespace StadiumTests;

static void Inspect(const FSection& A,const FSection& B,unsigned First,unsigned Length)
{
    Check(A.Material==B.Material && B.NumVertices>=A.NumVertices && B.NumIndices>=A.NumIndices);
    Check(!std::memcmp(A.Indices,B.Indices,A.NumIndices*sizeof(uint32_t)));
    for(unsigned J=0;J<A.NumVertices;++J)
        Check((J>=First && J<First+Length)==bool(std::memcmp(A.Vertices+J*sizeof(FVertex),
              B.Vertices+J*sizeof(FVertex),sizeof(FVertex))));
    if(B.NumVertices==A.NumVertices)
    {
        Check(!Length && B.NumIndices==A.NumIndices);
        return;
    }
    using StreetNormals::Read;
    double MinArea=1.e9,MinDot=1.;
    std::vector<bool> Seen(B.NumVertices);
    for(unsigned J=0;J<B.NumIndices;J+=3)
    {
        const auto I=B.IndexAt(J);
        if(J<A.NumIndices && (I<First || I>=First+Length)) continue;
        FVertex V[3];
        for(unsigned K=0;K<3;++K)
        {
            const auto Id=B.IndexAt(J+K);
            Check(Id<B.NumVertices && (Id>=A.NumVertices || (Id>=First && Id<First+Length)));
            Seen[Id]=true;
            V[K]=B.Vertex(Id);
        }
        const auto P=Read(V[0].Position);
        const auto N=(Read(V[2].Position)-P).Cross(Read(V[1].Position)-P);
        MinArea=std::min(MinArea,.5*N.Length());
        for(auto& Corner:V)
        {
            const auto U=Read(Corner.Normal);
            Check(std::abs(U.Length()-1.)<1.e-5 && std::isfinite(Corner.UV[0]) && std::isfinite(Corner.UV[1]));
            MinDot=std::min(MinDot,N.Unit().Dot(U));
        }
    }
    std::cout<<"MI"<<B.Material<<" vertices +"<<B.NumVertices-A.NumVertices
             <<" faces +"<<(B.NumIndices-A.NumIndices)/3<<" min area mm2 "<<MinArea*100.
             <<" normal dot "<<MinDot<<std::endl;
    Check(MinDot>.90 && MinArea>.001);
    Check(std::all_of(Seen.begin()+A.NumVertices,Seen.end(),[](bool V){return V;}));
}

int main(int Argc,char** Argv)
{
    Check(Argc==3 || Argc==4);
    const fs::path Before(Argv[1]),After(Argv[2]);
    Check(fs::weakly_canonical(Before)!=fs::weakly_canonical(After));
    constexpr auto FileName="city_39.p35";
    const auto City=Load(Before/FileName),Detail=Load(Before/"detail_39.p35");
    Mesh S,D;
    Check(!Parse(City,S) && !Parse(Detail,D));
    const auto Original=S;
    std::vector<Platform::Part> T(S.size());
    Check(!TownDoor::Prepare("detail_39",Original,3,S[3],T[3]));
    auto Bad=S;
    Bad[14].NumVertices--;
    Check(!TownDoor::Prepare("city_39",Original,14,Bad[14],T[14]));
    Bad=S;
    Bad[3].Indices=nullptr;
    Check(!TownDoor::Prepare("city_39",Original,3,Bad[3],T[3]));
    for(unsigned J=0;J<S.size();++J)
    {
        Check(TownDoor::Prepare("city_39",Original,J,S[J],T[J]));
        if(J==2 || J==3 || J==14)
            Check(!TownDoor::Prepare("city_39",Original,J,S[J],T[J]));
    }
    unsigned Faces=0;
    for(unsigned J=0;J<S.size();++J)
    {
        Inspect(Original[J],S[J],J==2 ? 680 : J==3 ? 3234 : 0,J==2 ? 48 : J==3 ? 36 : 0);
        Faces+=S[J].NumIndices/3;
    }
    std::cout<<"city_39 total "<<Faces<<" faces"<<std::endl;
    if(Argc==3)
    {
        Save(After/FileName,S);
        Save(After/"detail_39.p35",D);
    }
    const auto Result=Load(After/FileName);
    Mesh Compare;
    Check(!Parse(Result,Compare) && Compare.size()==S.size());
    for(unsigned J=0;J<S.size();++J) Inspect(Compare[J],S[J],0,0);
    Check(Detail==Load(After/"detail_39.p35"));
}
