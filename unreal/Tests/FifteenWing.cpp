#include "../Source/PosadkaBake/Private/P35FifteenWing.h"
#include "../Source/PosadkaBake/Private/P35Steering.h"
#include "../Source/PosadkaBake/Private/P35Arch.h"
#include "../Source/PosadkaBake/Private/P35HeatedGlass.h"
#include "../Source/PosadkaBake/Private/P35FactoryDetails.h"
#include <array>
#include <cassert>
#include <map>
#include <filesystem>
#include <fstream>
#include <iostream>

using namespace PosadkaBake;
namespace fs=std::filesystem;

static auto Read(const fs::path& File,std::vector<FSection>& Parts)
{
    std::ifstream In(File,std::ios::binary|std::ios::ate);
    assert(In);
    std::vector<uint8_t> Data(std::size_t(In.tellg()));
    In.seekg(0);
    assert(In.read(reinterpret_cast<char*>(Data.data()),Data.size()));
    assert(!Parse(Data,Parts));
    return Data;
}

static void Check(const fs::path& Root,int Panel)
{
    constexpr int Id=15,Source=4;
    const auto File=Panel<0 ? Root/"meshes/partner.p35" : Root/("panels/partner_"+std::to_string(Panel)+".p35");
    std::vector<FSection> Parts;
    const auto Data=Read(File,Parts);
    std::vector<uint8_t> Trimmed;
    if (Panel<0)
    {
        std::vector<FSection> Steering;
        const auto Wheel=Read(Root/"meshes/saray_steering.p35",Steering);
        assert(SplitSteering(Source,Parts,Steering,Trimmed));
    }
    std::vector<std::vector<FVertex>> Fitted;
    Coachwork::SeatRails(Source,Parts,Fitted);
    FRefinedSection Arches;
    assert(Arch::Fit(Source,Parts,Arches));
    std::vector<FRefinedSection> Storage;
    assert(RefineBody(Parts,Storage,Panel<0 ? Refinement::LimitCM : 6.,Arch::Detail(Panel<0 ? 0 : Source)));
    assert(Coachwork::Dress(Source,File.stem().string(),Parts,Storage));
    assert(Coachwork::ShapeBody(Source,Storage));
    Coachwork::MarkGlass(Parts,Storage);
    assert(Coachwork::Finish(Source,Parts,Storage));
    assert(Samara::Build(Id,Panel,Parts,Storage));
    assert(HeatedGlass::Build(Id,Panel,PosadkaLineup::Year[Id],Parts,Storage));
    assert(FactoryDetails::Build(Id,Panel,Parts,Storage));
    for (std::size_t I=0;I<Parts.size();++I)
    {
        if (Panel==14 && Parts[I].Material==18)
        {
            Storage[I]={};
            Parts[I]=Storage[I].View(4);
        }
        for (auto& V:Storage[I].Vertices)
            assert(Vintage::Transform(V,FifteenBody::Form));
    }
    assert(FifteenWing::Apply(Panel,Parts,Storage));
    unsigned Diagonal=0,Lamp=0,Blade=0,Smooth=0;
    std::map<std::array<float,3>,Coachwork::V3> Fold;
    for (const auto& S:Parts)
    {
        if (S.Material!=21 && S.Material!=1 && S.Material!=4) continue;
        for (unsigned I=0;I<S.NumVertices;++I)
        {
            const auto V=S.Vertex(I);
            const auto [X,Y,Z]=Vintage::Point(V);
            assert(std::abs(std::hypot(V.Normal[0],V.Normal[1],V.Normal[2])-1.)<.01);
            if (S.Material==4 && X< -215. && Z>101.)
            {
                assert(X> -217. && std::abs(Y)<13. && Z<105. && V.Normal[0]<-.5f);
                ++Lamp;
            }
            if (S.Material==1 && X< -210. && std::abs(Y)<28. && Z>61. && Z<80.)
                assert(!Coachwork::FrontTrim::Match(V,.46,0.));
            if (S.Material!=21) continue;
            if (X< -213. && Z>103.) ++Blade;
            if (X< -197. && std::abs(Y)<53. && Z>90. && Z<98. && V.UV[1]<.15f)
            {
                const Coachwork::V3 N{V.Normal[0],V.Normal[1],V.Normal[2]};
                const auto [It,Added]=Fold.emplace(std::array{V.Position[0],V.Position[1],V.Position[2]},N);
                if (!Added)
                {
                    assert(N.Dot(It->second)>.9999);
                    ++Smooth;
                }
            }
            if (Z<61. || Z>77.5 || std::abs(FifteenWing::SkinX(Y,Z)-X)>.001) continue;
            const double Gap=std::abs(Y)-FifteenWing::Cut(Z);
            if (std::abs(std::abs(Gap)-.2)<.001)
            {
                assert(Panel<0 || (Gap<0.)==(Panel==14));
                ++Diagonal;
            }
        }
        if (Panel==0 && S.Material==4) continue;
        for (unsigned I=0;I<S.NumIndices;I+=3)
        {
            auto P=[&](unsigned J){return Vintage::Point(S.Vertex(S.IndexAt(I+J)));};
            const auto N=(P(2)-P(0)).Cross(P(1)-P(0));
            for (int K=0;K<3;++K)
            {
                const auto V=S.Vertex(S.IndexAt(I+K));
                assert(N.Dot({V.Normal[0],V.Normal[1],V.Normal[2]})>0.);
            }
        }
    }
    if (Panel!=0) assert(Smooth>40);
    assert(Lamp==(Panel==0 ? 0 : 65*13));
    assert((Blade>100)==(Panel!=0));
    assert(Diagonal>=(Panel<0 ? 40 : 20));
    std::cout<<"Panel "<<Panel<<", seam "<<Diagonal<<", stop "<<Lamp<<", smooth "<<Smooth<<std::endl;
}

int main(int Argc,char** Argv)
{
    const fs::path Root=Argc>1 ? Argv[1] : "unreal/Content/PosadkaData";
    for (int Panel:{14,0,-1}) Check(Root,Panel);
}
