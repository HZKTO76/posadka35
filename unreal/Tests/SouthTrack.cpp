// Full southern pair with the same pass order as PosadkaBakeCommandlet.
#include "P35SouthTrack.h"
#include "P35StreamFit.h"
#include "P35SouthPosts.h"
#include "P35StreetLamps.h"
#include "StadiumIO.h"

using namespace StadiumTests;

static void Same(const FSection& A,const FSection& B)
{
    Check(A.Material==B.Material && A.NumVertices==B.NumVertices && A.NumIndices==B.NumIndices);
    Check(!std::memcmp(A.Vertices,B.Vertices,A.NumVertices*sizeof(FVertex)));
    Check(!std::memcmp(A.Indices,B.Indices,A.NumIndices*sizeof(uint32_t)));
}

static void CheckNormals(const FSection& S)
{
    using StreetNormals::Read;
    double Worst=1.;
    std::vector<bool> Used(S.NumVertices);
    for(unsigned J=0;J<S.NumIndices;J+=3)
    {
        FVertex V[3];
        for(unsigned K=0;K<3;++K)
        {
            const unsigned I=S.IndexAt(J+K);
            Used.at(I)=true;
            V[K]=S.Vertex(I);
        }
        const auto P=Read(V[0].Position);
        const auto N=(Read(V[2].Position)-P).Cross(Read(V[1].Position)-P);
        Check(N.Length()>1.);
        for(const auto& A:V)
        {
            const auto B=Read(A.Normal);
            Check(std::abs(B.Length()-1.)<1.e-5 && B.Dot(N.Unit())>.92);
            Worst=std::min(Worst,B.Dot(N.Unit()));
            Check(std::isfinite(A.UV[0]) && std::isfinite(A.UV[1]));
        }
    }
    Check(std::all_of(Used.begin(),Used.end(),[](bool U){return U;}));
    std::cout<<"MI"<<S.Material<<" min normal dot "<<Worst<<"\n";
}

static void Test(const fs::path& Raw,const fs::path& Root,const std::string& Name,bool Verify)
{
    const auto Pair=SouthTrack::Partner(Name);
    const bool Detail=Name=="detail_40";
    Check(Pair==(Detail ? "city_40" : "detail_40"));
    const auto Main=Load(Raw/(Name+".p35"));
    const auto Other=Load(Raw/(std::string(Pair)+".p35"));
    const auto Reference=Load(Root/"Posts"/(Name+".p35"));
    Mesh Parts,Previous;
    Check(!Parse(Main,Parts) && !Parse(Reference,Previous) && Parts.size()==8 && Previous.size()==8);
    SouthTrack::Storage Store;
    for(unsigned J=0;J<9;++J)
    {
        auto Bad=Parts;
        auto& S=Bad[Detail ? 1 : 5];
        if(J==0) S.Material++;
        if(J==1) --S.NumVertices;
        if(J==2) S.Vertices=nullptr;
        if(J==3) S.Indices=nullptr;
        if(J==4) S.NumIndices-=3;
        if(J==5) Bad.pop_back();
        Check(!SouthTrack::Prepare(J==6 ? "city_39" : Name,J==7 ? Other : Main,
                                   J==8 ? Main : Other,Bad,Store));
        Check(Store.Ties.Vertices.empty() && Store.Bed.empty() && Store.Rail.empty());
    }
    Check(SouthTrack::Prepare(Name,Main,Other,Parts,Store));
    Check(!SouthTrack::Prepare(Name,Main,Other,Parts,Store));
    SouthPosts::Storage Posts;
    StreamFit::Storage Water;
    if(Detail)
    {
        Check(StreamFit::Prepare(Name,Parts,Water));
        Check(SouthPosts::Prepare(Name,Parts,Posts));
    }
    const StreetLamps::Layout Layout(Name,Parts);
    KharovskStation::Storage Lit(Parts.size());
    unsigned Count=0;
    for(size_t K=0;K<Parts.size();++K)
    {
        auto& S=Parts[K];
        S=Layout.Prepare(Name,S,Lit[K].V,Lit[K].I);
        Count+=S.NumIndices/3;
        if(Detail ? K!=1 : (K!=5 && K!=6)) { Same(S,Previous[K]); continue; }
        const auto& Ref=Previous[K];
        const unsigned AddV=Detail ? 34080 : K==5 ? 50 : 0;
        const unsigned AddF=Detail ? 20448 : K==5 ? 30 : 0;
        Check(S.Material==Ref.Material && S.NumVertices==Ref.NumVertices+AddV &&
              S.NumIndices==Ref.NumIndices+AddF*3 &&
              !std::memcmp(S.Indices,Ref.Indices,Ref.NumIndices*sizeof(uint32_t)));
        CheckNormals(S);
        if(!Detail)
            for(unsigned I=0;I<Ref.NumVertices;++I)
            {
                const auto A=Ref.Vertex(I),B=S.Vertex(I);
                if(K==6 || !(I==353 || I==361 || I==363 || I==371 || I==373 || I==381))
                    Check(A.Position[0]==B.Position[0] && A.Position[1]==B.Position[1]);
                if((K==6 && I<88*24) || (K==5 && (I<330 || I%10==0 || I%10==2 || I%10>=8)))
                    Check(A.Position[2]==B.Position[2]);
            }
    }
    Check(Count==(Detail ? 46906u : 8911u));
    const auto Dest=Root/"After"/(Name+".p35");
    if(!Verify) Save(Dest,Parts);
    const auto Saved=Load(Dest);
    Mesh Result;
    Check(!Parse(Saved,Result) && Result.size()==Parts.size());
    for(size_t K=0;K<Parts.size();++K) Same(Result[K],Parts[K]);
    std::cout<<Name<<" "<<Count<<" triangles, "<<Parts.size()<<" sections\n";
}

int main(int Argc,char** Argv)
{
    Check(Argc==3 || Argc==4);
    const fs::path Raw(Argv[1]),Root(Argv[2]);
    Check(fs::weakly_canonical(Raw)!=fs::weakly_canonical(Root/"After"));
    Check(SouthTrack::Partner("detail_39").empty() && SouthTrack::Partner("city_56").empty());
    for(const std::string Name:{"city_40","detail_40"}) Test(Raw,Root,Name,Argc==4);
}
