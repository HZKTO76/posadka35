#include "../Source/PosadkaBake/Private/P35Sputniki.h"
#include "../Source/PosadkaBake/Private/P35HeatedGlass.h"
#include "../Source/PosadkaBake/Private/P35Arch.h"
#include "../Source/PosadkaBake/Private/P35FactoryBrake.h"
#include "../Source/PosadkaBake/Private/P35Steering.h"
#include <cassert>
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
    std::array<unsigned,24> Count{};
    for (std::size_t K=0;K<Parts.size();++K)
    {
        const auto& S=Parts[K];
        const auto& G=Storage[K];
        Count.at(S.Material)=S.NumVertices;
        assert(!G.Indices.empty() && G.Indices.size()%3==0);
        assert(S.NumVertices==G.Vertices.size() && S.NumIndices==G.Indices.size());
        assert(S.Vertices==G.View(S.Material).Vertices && S.Indices==G.View(S.Material).Indices);
        for (const auto& V:G.Vertices)
        {
            const auto P=Vintage::Point(V);
            assert(P.Dot(P)<300.*300.);
            assert(std::abs(std::hypot(V.Normal[0],V.Normal[1],V.Normal[2])-1.)<.001);
        }
        if ((Panel==8 || Panel==9) && S.Material==1)
            for (const auto& V:G.Vertices)
                assert(V.Position[0]>96.f && V.Position[0]<106.f && V.Position[2]>60.f);
        if ((Panel==2 || Panel==3) && S.Material>=19)
            for (const auto& V:G.Vertices) assert(!V.Color[3]);
        if ((Panel==2 || Panel==14) && S.Material==18)
            for (const auto& V:G.Vertices)
                assert(std::abs(V.Position[1])<26.2 && (Panel==2 ? V.Position[0]>203. : V.Position[0]<-193.) &&
                       (Panel==2 ? V.Position[2]<49. : V.Position[2]>62.));
        // Унаследованные внутренние элементы салона и двигателя содержат
        // двусторонние листы. Для наружных поверхностей проверяем весь обход.
        const bool Outer=S.Material!=1 || (Panel!=0 && Panel!=4 && (Panel<10 || Panel>13));
        if (Panel>=0 && Outer)
            for (std::size_t I=0;I<G.Indices.size();I+=3)
            {
                auto V=[&](int J){return G.Vertices.at(G.Indices[I+J]);};
                const auto A=Vintage::Point(V(0));
                const auto Face=(Vintage::Point(V(2))-A).Cross(Vintage::Point(V(1))-A);
                assert(Face.Dot(Face)>1.e-13);
                for (int J=0;J<3;++J)
                {
                    const auto P=V(J);
                    const auto& N=P.Normal;
                    assert(Face.Dot({N[0],N[1],N[2]})>0.);
                }
            }
    }
    if (Panel==0 || Panel==-1) assert(Count[4]>1000 && Count[5]>=714);
    if (Panel==5 || Panel==6) assert(Count[3]>400 && Count[5]>600);
    if (Panel==2 || Panel==14) assert(Count[18]>0);
}

int main(int argc,char** argv)
{
    const fs::path Root=argc>1 ? argv[1] : "unreal/Content/PosadkaData";
    for (int Id:{2,12,13})
        for (int Panel=-1;Panel<=14;++Panel) Check(Root,Id,Panel);
    std::cout<<"Sputniki: 45 panels and 3 assembled bodies\n";
}
