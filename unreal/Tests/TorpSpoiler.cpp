#include "../Source/PosadkaBake/Private/P35TorpSpoiler.h"
#include "../Source/PosadkaBake/Private/P35HeatedGlass.h"
#include "../Source/PosadkaBake/Private/P35FactoryDetails.h"
#include "../Source/PosadkaBake/Private/P35Steering.h"
#include "../Source/PosadkaBake/Private/P35Arch.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>

using namespace PosadkaBake;
using Vintage::Point;
namespace fs=std::filesystem;

static auto Read(const fs::path& File,std::vector<FSection>& Parts)
{
    std::ifstream In(File,std::ios::binary|std::ios::ate);
    assert(In);
    std::vector<uint8_t> Bytes(std::size_t(In.tellg()));
    In.seekg(0);
    assert(In.read(reinterpret_cast<char*>(Bytes.data()),Bytes.size()));
    assert(!Parse(Bytes,Parts));
    return Bytes;
}

static FRefinedSection Check(const fs::path& Root,int Panel)
{
    const auto File=Panel<0 ? Root/"meshes/torp.p35" : Root/"panels/torp_14.p35";
    std::vector<FSection> Parts;
    const auto Bytes=Read(File,Parts);
    std::vector<uint8_t> Trimmed;
    FRefinedSection Arches;
    if (Panel<0)
    {
        std::vector<FSection> Steering;
        const auto Wheel=Read(Root/"meshes/saray_steering.p35",Steering);
        assert(SplitSteering(3,Parts,Steering,Trimmed));
    }
    std::vector<std::vector<FVertex>> Fitted;
    Coachwork::SeatRails(3,Parts,Fitted);
    assert(Arch::Fit(3,Parts,Arches));
    std::vector<FRefinedSection> Storage;
    assert(RefineBody(Parts,Storage,6.,Arch::Detail(3)));
    assert(Coachwork::Dress(3,File.stem().string(),Parts,Storage));
    assert(Coachwork::ShapeBody(3,Storage));
    Coachwork::MarkGlass(Parts,Storage);
    assert(Coachwork::Finish(3,Parts,Storage));
    assert(HeatedGlass::Build(3,Panel,PosadkaLineup::Year[3],Parts,Storage));
    assert(FactoryDetails::Build(3,Panel,Parts,Storage));
    const auto Before=Storage;
    const auto Initial=Parts.size();
    assert(TorpSpoiler::Apply(3,Parts,Storage));
    assert(Parts.size()==Initial);
    assert(TorpSpoiler::Apply(Panel,Parts,Storage));
    assert(Parts.size()==Initial+(Panel==14) && Parts.size()==Storage.size());

    FRefinedSection Signal;
    unsigned Light=0,Feet=0;
    for (std::size_t K=0;K<Parts.size();++K)
    {
        const auto& S=Parts[K];
        const auto& G=Storage[K];
        const auto First=K<Initial ? Before[K].Vertices.size() : 0;
        const auto Start=K<Initial ? Before[K].Indices.size() : 0;
        assert(S.Vertices==G.View(S.Material).Vertices && S.Indices==G.View(S.Material).Indices);
        assert(S.NumVertices==G.Vertices.size() && S.NumIndices==G.Indices.size());
        if (First) assert(!std::memcmp(G.Vertices.data(),Before[K].Vertices.data(),First*sizeof(FVertex)));
        if (Start) assert(std::equal(Before[K].Indices.begin(),Before[K].Indices.end(),G.Indices.begin()));
        const bool Added=S.Material==20 || S.Material==1 || S.Material==4;
        assert((S.NumVertices>First)==Added && (S.NumIndices>Start)==Added);
        if (!Added) continue;
        if (S.Material==4)
        {
            ++Light;
            assert((First>0)==(Panel<0));
        }
        for (std::size_t I=First;I<S.NumVertices;++I)
        {
            const auto& V=G.Vertices[I];
            const auto [X,Y,Z]=Point(V);
            assert(X> -207. && X< -171. && std::abs(Y)<67. && Z>90. && Z<108.);
            if (S.Material==4)
            {
                assert(X< -205.3 && std::abs(Y)<13. && Z>103. && Z<106.5);
                assert(V.Color[0]>75 && V.Color[1]<12 && V.Normal[0]<-.75f);
                assert(V.UV[0]>=0.f && V.UV[0]<=1.f && V.UV[1]>=0.f && V.UV[1]<=1.f);
                Signal.Vertices.push_back(V);
            }
            else if (S.Material==20) assert(V.Color[3]==255);
            else if (Coachwork::FrontTrim::Match(V,.64,.025) && X> -200.) ++Feet;
        }
        for (std::size_t I=Start;I<S.NumIndices;I+=3)
        {
            auto At=[&](int J){return G.Vertices.at(G.Indices[I+J]);};
            const auto A=Point(At(0));
            const auto Face=(Point(At(2))-A).Cross(Point(At(1))-A);
            assert(Face.Dot(Face)>1.e-14);
            for (int J=0;J<3;++J)
            {
                assert(G.Indices[I+J]>=First);
                const auto V=At(J);
                const auto& N=V.Normal;
                assert(std::abs(std::hypot(N[0],N[1],N[2])-1.)<.001);
                assert(Face.Dot({N[0],N[1],N[2]})>0.);
            }
        }
    }
    assert(Feet==4*2*25 && Light==1 && Signal.Vertices.size()>500);
    return Signal;
}

int main(int argc,char** argv)
{
    const fs::path Root=argc>1 ? argv[1] : "unreal/Content/PosadkaData";
    const auto Lid=Check(Root,14),Car=Check(Root,-1);
    assert(Lid.Vertices.size()==Car.Vertices.size());
    assert(!std::memcmp(Lid.Vertices.data(),Car.Vertices.data(),Lid.Vertices.size()*sizeof(FVertex)));
    std::cout<<"Torp spoiler: four mounts and one MI_4 lamp on door and body\n";
}
