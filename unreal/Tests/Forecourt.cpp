// Replay the two station bakes and isolate the new city approach from the trackside work.
#include "P35StationTruss.h"
#include "P35RailSection.h"
#include "P35SleeperEnds.h"
#include "P35StreetLamps.h"
#include "P35Forecourt.h"
#include "StadiumIO.h"
using namespace StadiumTests;

static void Inspect(const FSection& S,const FSection& Old,bool City)
{
    const unsigned Start=City ? 842 : 584, End=City ? 898 : 704;
    const unsigned Last=City ? Old.NumIndices/3 : 14410;
    const unsigned Extra=(S.NumIndices-Old.NumIndices)/3;
    double MinArea=1.e10,MinDot=1.;
    unsigned Count=0;
    for(unsigned J=0;J<S.NumIndices/3;++J)
    {
        if((J<Start || J>=End) && (J<Last || J>=Last+Extra)) continue;
        ++Count;
        const auto Vertex=[&](unsigned K)
        {
            const auto Index=S.IndexAt(3*J+K);
            Check(Index<S.NumVertices);
            return S.Vertex(Index);
        };
        const FVertex A=Vertex(0),B=Vertex(1),C=Vertex(2);
        using StreetNormals::Read;
        const auto P=Read(A.Position);
        const auto N=(Read(C.Position)-P).Cross(Read(B.Position)-P);
        MinArea=std::min(MinArea,N.Length()*.5);
        for(const auto& V:{A,B,C})
        {
            Check(std::isfinite(V.UV[0]) && std::isfinite(V.UV[1]));
            const auto U=Read(V.Normal);
            Check(std::abs(U.Length()-1.)<1.e-5);
            MinDot=std::min(MinDot,U.Dot(N.Unit()));
        }
    }
    std::cout<<"MI"<<S.Material<<" faces "<<Count<<" extra "<<Extra<<" min area mm2 "
             <<MinArea*100.<<" normal dot "<<MinDot<<std::endl;
    Check(MinArea>.001 && MinDot>.89);
}

int main(int Argc,char** Argv)
{
    Check(Argc==4 || Argc==5);
    const fs::path Raw(Argv[1]),Before(Argv[2]),After(Argv[3]);
    for(const auto& P:{Raw,Before}) Check(fs::weakly_canonical(P)!=fs::weakly_canonical(After));
    const auto City=Load(Raw/"city_39.p35"),Detail=Load(Raw/"detail_39.p35");
    for(const std::string Name:{"city_39","detail_39"})
    {
        const bool Solid=Name=="city_39";
        const auto FileName=Name+".p35";
        const auto& Other=Solid ? Detail : City;
        const auto Old=Load(Before/FileName);
        Mesh Expected,Parts;
        KharovskStation::Storage Station;
        SleeperEnds::Storage Ends;
        RailSection::Storage Track;
        Catenary::Storage Wire;
        Platform::Storage Deck;
        Platform::Part Entry;
        Check(!Parse(Old,Expected));
        Check(KharovskStation::Prepare(Name,Solid ? City : Detail,Other,Parts,Station));
        if(!Solid) Check(SleeperEnds::Prepare(Name,Parts,Ends));
        Check(RailSection::Prepare(Name,Other,Parts,Track));
        if(Solid) Check(Platform::Prepare(Name,Parts,Deck));
        const unsigned Slot=Solid ? 5 : 1;
        Check(!Forecourt::Prepare("city_40",City,Parts,Entry));
        Check(!Forecourt::Prepare(Name,Detail,Parts,Entry));
        auto Bad=Parts;
        Bad[Slot].NumVertices=12;
        Check(!Forecourt::Prepare(Name,City,Bad,Entry));
        Bad[Slot]=Parts[Slot];
        Bad[Slot].Indices=nullptr;
        Check(!Forecourt::Prepare(Name,City,Bad,Entry));
        Check(Forecourt::Prepare(Name,City,Parts,Entry));
        Check(!Forecourt::Prepare(Name,City,Parts,Entry));
        if(!Solid)
        {
            Check(Catenary::Prepare(Name,Parts,Wire));
            Check(StationTruss::Prepare(Name,Parts,Wire));
        }
        const StreetLamps::Layout Layout(Name,Parts);
        KharovskStation::Storage Lit(Parts.size());
        unsigned Total=0;
        for(unsigned K=0;K<Parts.size();++K)
        {
            auto& S=Parts[K];
            S=Layout.Prepare(Name,S,Lit[K].V,Lit[K].I);
            Total+=S.NumIndices/3;
            const auto& E=Expected.at(K);
            if(K==Slot) {Inspect(S,E,Solid);continue;}
            Check(S.Material==E.Material && S.NumVertices==E.NumVertices && S.NumIndices==E.NumIndices);
            Check(!std::memcmp(S.Vertices,E.Vertices,S.NumVertices*sizeof(FVertex)));
            Check(!std::memcmp(S.Indices,E.Indices,S.NumIndices*sizeof(uint32_t)));
        }
        std::cout<<Name<<" triangles "<<Total<<" sections "<<Parts.size()<<std::endl;
        if(Argc==4) Save(After/FileName,Parts);
        else
        {
            const auto Result=Load(After/FileName);
            Mesh Control;
            Check(!Parse(Result,Control) && Control.size()==Parts.size());
            for(unsigned J=0;J<Parts.size();++J)
            {
                const auto& A=Control[J];const auto& B=Parts[J];
                Check(A.Material==B.Material && A.NumVertices==B.NumVertices && A.NumIndices==B.NumIndices);
                Check(!std::memcmp(A.Vertices,B.Vertices,B.NumVertices*sizeof(FVertex)));
                Check(!std::memcmp(A.Indices,B.Indices,B.NumIndices*sizeof(uint32_t)));
            }
        }
    }
}
