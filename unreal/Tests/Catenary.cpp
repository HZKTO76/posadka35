// Run the detail_39 commandlet passes in order and compare with the previous
// complete station export. Input files back FSection views for the entire test.
#include "P35Catenary.h"
#include "P35RailSection.h"
#include "P35SleeperEnds.h"
#include "P35StreetLamps.h"
#include "StadiumIO.h"

using namespace StadiumTests;
using StreetNormals::Read;

static void Same(const FSection& A,const FSection& B,bool Append=false)
{
    Check(A.Material==B.Material && B.NumVertices==A.NumVertices+(Append ? 13090u : 0u)
        && B.NumIndices==A.NumIndices+(Append ? 44640u : 0u));
    Check(!std::memcmp(A.Vertices,B.Vertices,sizeof(FVertex)*A.NumVertices));
    Check(!std::memcmp(A.Indices,B.Indices,sizeof(uint32_t)*A.NumIndices));
}

static void Inspect(const FSection& S)
{
    std::vector<bool> Used(S.NumVertices);
    double Worst=1.;
    for(unsigned I=19002;I<S.NumIndices;I+=3)
    {
        FVertex V[3];
        for(unsigned J=0;J<3;++J)
        {
            const auto Id=S.IndexAt(I+J);
            Check(Id>=10872 && Id<S.NumVertices);
            V[J]=S.Vertex(Id);
            Used[Id]=true;
        }
        const auto Origin=Read(V[0].Position);
        const auto Face=(Read(V[2].Position)-Origin).Cross(Read(V[1].Position)-Origin);
        Check(Face.Length()>.001);
        for(const auto& Point:V)
        {
            const auto N=Read(Point.Normal);
            Check(std::abs(N.Length()-1.)<1.e-5 && Face.Unit().Dot(N)>.9);
            Worst=std::min(Worst,Face.Unit().Dot(N));
            Check(std::isfinite(Point.UV[0]) && std::isfinite(Point.UV[1]));
        }
    }
    Check(std::all_of(Used.begin()+10872,Used.end(),[](bool V){return V;}));
    std::cout<<"14880 new faces, minimum normal dot "<<Worst<<"\n";
}

int main(int Argc,char** Argv)
{
    Check(Argc==4 || Argc==5);
    const fs::path Raw(Argv[1]),Prior(Argv[2]),Out(Argv[3]);
    for(const auto& P:{Raw,Prior}) Check(fs::weakly_canonical(P)!=fs::weakly_canonical(Out));
    const auto City=Load(Raw/"city_39.p35"),Detail=Load(Raw/"detail_39.p35");
    const auto Original=Load(Prior/"detail_39.p35");
    Mesh Parts,Reference;
    KharovskStation::Storage Station;
    SleeperEnds::Storage Ends;
    RailSection::Storage Rail;
    Catenary::Storage Line;
    constexpr auto Name="detail_39";
    Check(!Parse(Original,Reference) && Reference.size()==26);
    Check(KharovskStation::Prepare(Name,Detail,City,Parts,Station));
    Check(SleeperEnds::Prepare(Name,Parts,Ends));
    Check(RailSection::Prepare(Name,City,Parts,Rail));
    Check(!Catenary::Prepare("city_39",Parts,Line) && !Catenary::Prepare("detail_40",Parts,Line));
    for(int J=0;J<8;++J)
    {
        auto Bad=Parts;
        auto& S=Bad[3];
        File Vertices(S.Vertices,S.Vertices+S.NumVertices*sizeof(FVertex));
        File Indices(S.Indices,S.Indices+S.NumIndices*sizeof(uint32_t));
        S.Vertices=Vertices.data();
        S.Indices=Indices.data();
        if(J==0) S.Material=70;
        if(J==1) S.Vertices=nullptr;
        if(J==2) S.Indices=nullptr;
        if(J==3) S.NumIndices-=3;
        if(J==4) S.NumVertices--;
        if(J==5) Vertices[832*sizeof(FVertex)]^=1u;
        if(J==6) Indices[3*568*sizeof(uint32_t)]^=1u;
        if(J==7) Bad.pop_back();
        Check(!Catenary::Prepare(Name,Bad,Line) && Line.V.empty() && Line.I.empty());
    }
    Check(Catenary::Prepare(Name,Parts,Line));
    Check(!Catenary::Prepare(Name,Parts,Line));
    const StreetLamps::Layout Layout(Name,Parts);
    KharovskStation::Storage Lit(Parts.size());
    unsigned Total=0;
    for(unsigned K=0;K<Parts.size();++K)
    {
        auto& P=Parts[K];
        P=Layout.Prepare(Name,P,Lit[K].V,Lit[K].I);
        Same(Reference.at(K),P,K==3);
        Total+=P.NumIndices/3;
    }
    Check(Total==137696);
    Inspect(Parts[3]);
    const auto Solid=Load(Prior/"city_39.p35");
    Mesh Surface;
    Check(!Parse(Solid,Surface) && Surface.size()==19 && Surface[11].NumIndices==30808*3);
    if(Argc==4)
    {
        Save(Out/"detail_39.p35",Parts);
        Save(Out/"city_39.p35",Surface);
    }
    else
    {
        Check(Load(Out/"city_39.p35")==Solid);
        const auto Bytes=Load(Out/"detail_39.p35");
        Mesh Expected;
        Check(!Parse(Bytes,Expected) && Parts.size()==Expected.size());
        for(size_t J=0;J<Parts.size();++J) Same(Expected[J],Parts[J]);
    }
    std::cout<<"detail_39 "<<Total<<" triangles, 26 sections, original geometry retained\n";
}
