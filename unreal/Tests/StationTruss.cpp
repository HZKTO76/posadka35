// Isolate the five trusses in a full before / after export. All other
// detail sections, including the original posts and the wire runs, stay fixed.
#include "P35StationTruss.h"
#include "P35RailSection.h"
#include "P35SleeperEnds.h"
#include "P35StreetLamps.h"
#include "StadiumIO.h"

using namespace StadiumTests;
using StreetNormals::Read;

static void Compare(const FSection& A,const FSection& B,bool Truss)
{
    Check(A.Material==B.Material && B.NumVertices==A.NumVertices+(Truss ? 29400u : 0u)
        && B.NumIndices==A.NumIndices+(Truss ? 44100u : 0u));
    Check(!std::memcmp(A.Indices,B.Indices,A.NumIndices*sizeof(uint32_t)));
    unsigned Changed=0;
    for(unsigned K=0;K<A.NumVertices;++K)
    {
        const bool Beam=Truss && K>=880 && K<1192 && (K-880)%72<24;
        const auto P=A.Vertex(K),Q=B.Vertex(K);
        Check(Beam==bool(std::memcmp(&P,&Q,sizeof(P))));
        Changed+=unsigned(Beam);
    }
    Check(Changed==(Truss ? 120u : 0u));
}

static void Inspect(const FSection& S)
{
    double Worst=1.;
    unsigned Count=0;
    std::vector<bool> Used(S.NumVertices);
    for(unsigned I=0;I<S.NumIndices;I+=3)
    {
        const unsigned F=I/3;
        if(I<63642 && !(F>=592 && F<748 && (F-592)%36<12)) continue;
        ++Count;
        FVertex P[3];
        for(unsigned K=0;K<3;++K)
        {
            const auto Id=S.IndexAt(I+K);
            Check(Id<S.NumVertices && (I<63642 || Id>=23962));
            P[K]=S.Vertex(Id);
            Used[Id]=true;
        }
        const auto V=Read(P[0].Position);
        const auto N=(Read(P[2].Position)-V).Cross(Read(P[1].Position)-V);
        Check(N.Length()>1.);
        for(const auto& Q:P)
        {
            const auto Unit=Read(Q.Normal);
            Check(std::abs(Unit.Length()-1.)<1.e-6 && N.Unit().Dot(Unit)>.999);
            Worst=std::min(Worst,N.Unit().Dot(Unit));
            Check(std::isfinite(Q.UV[0]) && std::isfinite(Q.UV[1]));
        }
    }
    Check(Count==14760 && std::all_of(Used.begin()+23962,Used.end(),[](bool V){return V;}));
    std::cout<<Count<<" faces in 5 frames, min normal dot "<<Worst<<"\n";
}

int main(int Argc,char** Argv)
{
    Check(Argc==4 || Argc==5);
    const fs::path Raw(Argv[1]),Before(Argv[2]),After(Argv[3]);
    for(const auto& P:{Raw,Before}) Check(fs::weakly_canonical(P)!=fs::weakly_canonical(After));
    constexpr auto Name="detail_39";
    const auto City=Load(Raw/"city_39.p35"),Detail=Load(Raw/"detail_39.p35"),Old=Load(Before/"detail_39.p35");
    Mesh Parts,Expected;
    KharovskStation::Storage Station;
    SleeperEnds::Storage Ends;
    RailSection::Storage Track;
    Catenary::Storage Wires;
    Check(!Parse(Old,Expected) && Expected.size()==26);
    Check(KharovskStation::Prepare(Name,Detail,City,Parts,Station));
    Check(SleeperEnds::Prepare(Name,Parts,Ends));
    Check(RailSection::Prepare(Name,City,Parts,Track));
    Check(!StationTruss::Prepare(Name,Parts,Wires));
    Check(Catenary::Prepare(Name,Parts,Wires));
    Check(!StationTruss::Prepare("city_39",Parts,Wires));
    Check(!StationTruss::Prepare("detail_40",Parts,Wires));
    auto Bad=Parts;
    Bad[3].Vertices=nullptr;
    Check(!StationTruss::Prepare(Name,Bad,Wires));
    Bad=Parts;
    Bad[3].NumIndices-=3;
    Check(!StationTruss::Prepare(Name,Bad,Wires));
    Bad.pop_back();
    Check(!StationTruss::Prepare(Name,Bad,Wires));
    Wires.V[880].Color[0]^=1;
    Check(!StationTruss::Prepare(Name,Parts,Wires));
    Wires.V[880].Color[0]^=1;
    Check(StationTruss::Prepare(Name,Parts,Wires));
    Check(!StationTruss::Prepare(Name,Parts,Wires));
    const StreetLamps::Layout Layout(Name,Parts);
    KharovskStation::Storage Lit(Parts.size());
    unsigned Total=0;
    for(size_t K=0;K<Parts.size();++K)
    {
        auto& S=Parts[K];
        S=Layout.Prepare(Name,S,Lit[K].V,Lit[K].I);
        Total+=S.NumIndices/3;
        Compare(Expected.at(K),S,K==3);
    }
    Check(Total==152396);
    Inspect(Parts[3]);
    const auto Surface=Load(Before/"city_39.p35");
    Mesh Deck;
    Check(!Parse(Surface,Deck) && Deck.size()==19 && Deck[11].NumIndices==30808*3);
    if(Argc==4)
    {
        Save(After/"city_39.p35",Deck);
        Save(After/"detail_39.p35",Parts);
    }
    else
    {
        Check(Load(After/"city_39.p35")==Surface);
        const auto Bytes=Load(After/"detail_39.p35");
        Mesh Test;
        Check(!Parse(Bytes,Test) && Parts.size()==Test.size());
        for(size_t J=0;J<Parts.size();++J) Compare(Test[J],Parts[J],false);
    }
    std::cout<<"detail_39 "<<Total<<" triangles, 26 sections, 120 old beam vertices replaced\n";
}
