#include "../Source/PosadkaBake/Private/P35Sputniki.h"
#include "../Source/PosadkaBake/Private/P35SamaraDoors.h"
#include "../Source/PosadkaBake/Private/P35SamaraCabin.h"
#include "../Source/PosadkaBake/Private/P35SamaraShell.h"
#include "../Source/PosadkaBake/Private/P35Windscreen.h"
#include "../Source/PosadkaBake/Private/P35HeatedGlass.h"
#include "../Source/PosadkaBake/Private/P35Arch.h"
#include "../Source/PosadkaBake/Private/P35FactoryBrake.h"
#include "../Source/PosadkaBake/Private/P35Steering.h"
#include <cassert>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>

using namespace PosadkaBake;
namespace fs=std::filesystem;

static std::vector<uint8_t> Read(const fs::path& File,std::vector<FSection>& Parts)
{
    std::ifstream In(File,std::ios::binary|std::ios::ate);
    assert(In);
    std::vector<uint8_t> Bytes(std::size_t(In.tellg()));
    In.seekg(0);
    assert(In.read(reinterpret_cast<char*>(Bytes.data()),Bytes.size()));
    assert(!Parse(Bytes,Parts));
    return Bytes;
}

static void Check(const fs::path& Root,int Id,int Panel)
{
    const auto Source=PosadkaLineup::Cars[Id].Source;
    const std::string Name=PosadkaFleet::Cabin(Source).Id;
    const auto File=Panel<0 ? Root/"meshes"/(Name+".p35") :
        Root/"panels"/(Name+"_"+std::to_string(Panel)+".p35");
    std::vector<FSection> Parts,Steering;
    const auto Bytes=Read(File,Parts);
    std::vector<uint8_t> Trimmed;
    if (Panel<0)
    {
        const auto Wheel=Read(Root/"meshes"/"saray_steering.p35",Steering);
        assert(SplitSteering(Source,Parts,Steering,Trimmed));
    }
    FRefinedSection Body,Arches;
    std::array<FRefinedSection,4> Hubs;
    if (!Panel) assert(FactoryBrake::Split(Source,Parts,Body,Hubs));
    std::vector<std::vector<FVertex>> Fitted;
    Coachwork::SeatRails(Source,Parts,Fitted);
    assert(Arch::Fit(Source,Parts,Arches));
    std::vector<FRefinedSection> Storage;
    assert(RefineBody(Parts,Storage,6.,Arch::Detail(Source)));
    assert(Coachwork::Dress(Source,File.stem().string(),Parts,Storage));
    assert(Coachwork::ShapeBody(Source,Storage));
    Coachwork::MarkGlass(Parts,Storage);
    assert(Coachwork::Finish(Source,Parts,Storage));
    if (Id!=2) assert(Samara::Build(Id,Panel,Parts,Storage));
    assert(HeatedGlass::Build(Id,Panel,PosadkaLineup::Year[Id],Parts,Storage));
    assert(FactoryDetails::Build(Id,Panel,Parts,Storage));
    assert(Sputniki::Apply(Id,Panel,Parts,Storage));
    assert(SamaraDoors::Apply(Id,Panel,Parts,Storage));
    const auto Old=Parts;
    const bool Active=Panel<=0 || (Panel>=10 && Panel<=13);
    std::size_t First=0;
    if (Active)
    {
        const auto It=std::find_if(Old.begin(),Old.end(),[](const auto& Q){return Q.Material==1;});
        assert(It!=Old.end());
        const auto& G=Storage[It-Old.begin()];
        const auto Remove=[&](std::uint32_t Index)
        {
            const auto& V=G.Vertices.at(Index);
            return (Panel<=0 && (SamaraCabin::ExistingDash(V) || SamaraCabin::ExistingRest(V) || SamaraCabin::ExistingBoot(V))) ||
                ((Panel<0 || Panel>=10) && SamaraCabin::ExistingHandle(V));
        };
        for (std::size_t I=0;I<G.Indices.size();I+=3)
            if (!std::all_of(G.Indices.begin()+I,G.Indices.begin()+I+3,Remove)) First+=3;
    }
    assert(SamaraCabin::Apply(Id,Panel,Parts,Storage));
    assert(Parts.size()==Old.size());
    for (std::size_t K=0;K<Parts.size();++K)
    {
        const auto& S=Parts[K];
        const auto& G=Storage[K];
        assert(S.Material==Old[K].Material);
        if (!Active || S.Material!=1)
        {
            assert(S.Vertices==Old[K].Vertices && S.Indices==Old[K].Indices);
            continue;
        }
        assert(S.NumVertices==G.Vertices.size() && S.NumIndices==G.Indices.size());
        assert(S.Vertices==G.View(1).Vertices && S.Indices==G.View(1).Indices);
        assert(S.NumIndices>First+2000);
        const auto& Pivot=PosadkaFleet::Cabin(Source).Pivot;
        for (std::size_t I=First;I<G.Indices.size();I+=3)
        {
            auto V=[&](int J)->const FVertex&{return G.Vertices.at(G.Indices[I+J]);};
            const auto A=Vintage::Point(V(0));
            const auto Face=(Vintage::Point(V(2))-A).Cross(Vintage::Point(V(1))-A);
            assert(Face.Dot(Face)>1.e-13);
            for (int J=0;J<3;++J)
            {
                const auto& B=V(J);
                const auto P=Vintage::Point(B);
                const auto& N=B.Normal;
                assert(std::abs(std::hypot(N[0],N[1],N[2])-1.)<.001);
                assert(Face.Dot({N[0],N[1],N[2]})>0.);
                assert(std::hypot(P.X-Pivot.X,P.Y-Pivot.Y,P.Z-Pivot.Z)>18.);
                if (!Panel) assert(SamaraCabin::Preserve(B));
                if (Panel>0) assert(!SamaraCabin::Preserve(B));
            }
        }
    }
    if (Panel<=0) assert(Windscreen::Attach(Id,Parts,Storage));
    std::vector<std::pair<std::size_t,FVertex>> Fixed;
    const auto Metal=std::find_if(Parts.begin(),Parts.end(),[](const auto& Q){return Q.Material==1;});
    if (Panel<=0)
    {
        assert(Metal!=Parts.end());
        const auto& G=Storage[Metal-Parts.begin()];
        std::vector<bool> Rigid;
        for (const auto& V:G.Vertices)
        {
            const bool Keep=SamaraCabin::Preserve(V);
            if (Keep) Fixed.emplace_back(Rigid.size(),V);
            Rigid.push_back(Keep);
        }
        // Ни одна грань не должна растянуться между двумя системами координат.
        for (std::size_t I=0;I<G.Indices.size();I+=3)
            for (int J=1;J<=2;++J) assert(Rigid.at(G.Indices[I])==Rigid.at(G.Indices[I+J]));
        assert(Fixed.size()>30000);
    }
    assert(SamaraShell::Apply(Id,Parts,Storage));
    for (const auto& [I,Before]:Fixed)
    {
        const auto& After=Storage[Metal-Parts.begin()].Vertices.at(I);
        assert(!std::memcmp(&Before,&After,sizeof(FVertex)));
    }
}

int main(int argc,char** argv)
{
    const fs::path Root=argc>1 ? argv[1] : "unreal/Content/PosadkaData";
    for (int Id:{2,12,13})
        for (int Panel=-1;Panel<=14;++Panel) Check(Root,Id,Panel);
    std::cout<<"SamaraCabin: 45 panels and 3 assembled bodies\n";
}
