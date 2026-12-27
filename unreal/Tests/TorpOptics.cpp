#include "../Source/PosadkaBake/Private/P35TorpOptics.h"
#include "../Source/PosadkaBake/Private/P35FactoryDetails.h"
#include "../Source/PosadkaBake/Private/P35HeatedGlass.h"
#include "../Source/PosadkaBake/Private/P35Arch.h"
#include "../Source/PosadkaBake/Private/P35TorpGrille.h"
#include "../Source/PosadkaBake/Private/P35Steering.h"
#include "../Source/PosadkaBake/Private/P35TorpBody.h"
#include <cassert>
#include <filesystem>
#include <fstream>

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

struct Counts
{
    std::array<std::size_t,6> Removed{},Added{};
};

static void Faces(const FRefinedSection& G,int Panel,unsigned Slot,std::size_t First,bool Support)
{
    for (std::size_t I=First;I<G.Indices.size();I+=3)
    {
        const auto V=[&](int J)->const FVertex&{return G.Vertices.at(G.Indices[I+J]);};
        const auto A=Vintage::Point(V(0));
        if (Support && (A.X<185. || A.Z<54. || A.Z>84. || std::abs(A.Y)>66.)) continue;
        const auto Face=(Vintage::Point(V(2))-A).Cross(Vintage::Point(V(1))-A);
        assert(Face.Dot(Face)>1.e-13);
        for (int J=0;J<3;++J)
        {
            const auto& B=V(J);
            const auto& N=B.Normal;
            assert(std::abs(std::hypot(N[0],N[1],N[2])-1.)<.001);
            assert(Face.Dot({N[0],N[1],N[2]})>0.);
            if (Panel==5 || Panel==6) assert((B.Position[1]>0.f)==(Panel==6));
            if (Slot==3 || Slot==5) assert(B.UV[0]>=0.f && B.UV[0]<=1.f && B.UV[1]>=0.f && B.UV[1]<=1.f);
        }
    }
}

static Counts Check(const fs::path& Root,int Panel)
{
    constexpr int Id=3,Source=3;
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
    FRefinedSection Arches;
    std::vector<std::vector<FVertex>> Fitted;
    Coachwork::SeatRails(Source,Parts,Fitted);
    assert(Arch::Fit(Source,Parts,Arches));
    std::vector<FRefinedSection> Storage;
    assert(RefineBody(Parts,Storage,6.,Arch::Detail(Source)));
    assert(Coachwork::Dress(Source,File.stem().string(),Parts,Storage));
    assert(Coachwork::ShapeBody(Source,Storage));
    Coachwork::MarkGlass(Parts,Storage);
    assert(Coachwork::Finish(Source,Parts,Storage));
    assert(HeatedGlass::Build(Id,Panel,PosadkaLineup::Year[Id],Parts,Storage));
    assert(FactoryDetails::Build(Id,Panel,Parts,Storage));
    Counts Result;
    std::array<std::size_t,6> Old{};
    for (std::size_t K=0;K<Parts.size();++K)
    {
        const auto Slot=Parts[K].Material;
        const auto& G=Storage[K];
        if (Slot!=1 && Slot!=3 && Slot!=5) continue;
        for (std::size_t I=0;I<G.Indices.size();I+=3)
        {
            const auto Remove=[&](std::uint32_t A)
            {
                const auto& V=G.Vertices[A];
                return Slot==1 ? TorpOptics::Original(V) || TorpGrille::Original(V) : V.Position[0]>190.f;
            };
            if (!std::all_of(G.Indices.begin()+I,G.Indices.begin()+I+3,Remove)) Old[Slot]+=3;
        }
        if (Panel>1) assert(!Old[Slot]);
        Result.Removed[Slot]=G.Indices.size()-Old[Slot];
    }
    const auto Original=Parts;
    assert(TorpOptics::Apply(Panel,Parts,Storage));
    assert(TorpGrille::Apply(Panel,Parts,Storage));
    for (std::size_t K=0;K<Parts.size();++K)
    {
        const auto& S=Parts[K];
        const auto& G=Storage[K];
        const auto Slot=S.Material;
        if (Slot!=1 && Slot!=3 && Slot!=5)
        {
            assert(S.Vertices==Original[K].Vertices && S.Indices==Original[K].Indices);
            if (Slot==20 && (Panel==0 || Panel==1))
            {
                for (auto& V:Storage[K].Vertices) assert(Vintage::Transform(V,TorpBody::Form));
                Faces(G,Panel,Slot,0,true);
            }
            continue;
        }
        assert(S.NumVertices==G.Vertices.size() && S.NumIndices==G.Indices.size());
        assert(S.Vertices==G.View(Slot).Vertices && S.Indices==G.View(Slot).Indices);
        if (Panel==0) assert(S.NumIndices==Old[Slot]);
        else assert(S.NumIndices>Old[Slot]);
        Result.Added[Slot]=G.Indices.size()-Old[Slot];
        if (Panel!=0) Faces(G,Panel,Slot,Old[Slot],false);
        if (Panel>=0)
        {
            for (auto& V:Storage[K].Vertices) assert(Vintage::Transform(V,TorpBody::Form));
            Faces(G,Panel,Slot,0,Panel<=1);
        }
    }
    return Result;
}

int main(int argc,char** argv)
{
    const fs::path Root=argc>1 ? argv[1] : "unreal/Content/PosadkaData";
    Counts Sum;
    for (int Panel:{0,1,5,6,7})
    {
        const auto Part=Check(Root,Panel);
        for (int Slot:{1,3,5})
        {
            Sum.Added[Slot]+=Part.Added[Slot];
            Sum.Removed[Slot]+=Part.Removed[Slot];
        }
    }
    const auto Body=Check(Root,-1);
    assert(Body.Added==Sum.Added);
    assert(Body.Removed==Sum.Removed);
}
