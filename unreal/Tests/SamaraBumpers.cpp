#include "../Source/PosadkaBake/Private/P35Sputniki.h"
#include "../Source/PosadkaBake/Private/P35SamaraDoors.h"
#include "../Source/PosadkaBake/Private/P35SamaraCabin.h"
#include "../Source/PosadkaBake/Private/P35SamaraShell.h"
#include "../Source/PosadkaBake/Private/P35SamaraFlanks.h"
#include "../Source/PosadkaBake/Private/P35Windscreen.h"
#include "../Source/PosadkaBake/Private/P35HeatedGlass.h"
#include "../Source/PosadkaBake/Private/P35Arch.h"
#include "../Source/PosadkaBake/Private/P35FactoryBrake.h"
#include "../Source/PosadkaBake/Private/P35Steering.h"
#include "../Source/PosadkaBake/Private/P35SamaraTrim.h"
#include <cassert>
#include <map>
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

using Position=std::array<float,3>;
using Edge=std::pair<Position,Position>;

// После объединения со вставкой должны остаться только внешняя кромка
// юбки, полка под фонарями и торцы у арок. Внутри разрывы недопустимы.
static void Surface(int Id,bool Front)
{
    using SamaraBumpers::Shell;
    FRefinedSection Paint,Trim;
    Shell{Front,Id==13}.Build(Paint,Trim);
    std::map<Edge,int> Edges;
    for (const auto* G:{&Paint,&Trim})
    {
        for (std::size_t K=0;K<G->Indices.size();K+=3)
        {
            const auto At=[&](int J)
            {
                const auto& P=G->Vertices.at(G->Indices[K+J]).Position;
                return Position{P[0],P[1],P[2]};
            };
            for (int J=0;J<3;++J)
            {
                const auto A=At(J),B=At((J+1)%3);
                assert(A!=B);
                ++Edges[std::minmax(A,B)];
            }
        }
        for (const auto& V:G->Vertices)
        {
            const auto [X,Y,Z]=Vintage::Point(V);
            assert(std::abs(Y)<82.51 && Z>22.9 && Z<61.);
            assert(std::hypot(X-(Front ? 129. : -117.),Z-28.08)>35.);
            if (!Front && std::abs(Y-45.)<5.) assert(Z>32.);
            if (!Front) assert(X>=(Id==13 ? -213. : -193.09));
        }
    }
    int Open=0;
    for (const auto& E:Edges)
    {
        if (E.second==1) ++Open;
        else assert(E.second==2);
    }
    assert(Open==4*Shell::End+2*(int(std::size(Shell::Rows))-1-(Front ? 0 : 12)));
}

static void Winding(const FRefinedSection& G,std::size_t Start)
{
    for (std::size_t I=Start;I<G.Indices.size();I+=3)
    {
        auto V=[&](int J)->const FVertex&{return G.Vertices.at(G.Indices[I+J]);};
        const auto A=Vintage::Point(V(0));
        const auto Face=(Vintage::Point(V(2))-A).Cross(Vintage::Point(V(1))-A);
        assert(Face.Dot(Face)>1.e-13);
        for (int J=0;J<3;++J)
        {
            const auto& N=V(J).Normal;
            assert(std::abs(std::hypot(N[0],N[1],N[2])-1.)<.001);
            assert(Face.Dot({N[0],N[1],N[2]})>0.);
        }
    }
}

static std::size_t Check(const fs::path& Root,int Id,int Panel)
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

    assert(SamaraCabin::Apply(Id,Panel,Parts,Storage));
    if (Panel<=0) assert(Windscreen::Attach(Id,Parts,Storage));
    assert(SamaraShell::Apply(Id,Parts,Storage));
    assert(SamaraFlanks::Apply(Id,Panel,Parts,Storage));
    assert(SamaraTrim::Apply(Id,Panel,Parts,Storage));
    std::size_t Last=0;
    for (std::size_t K=0;K<Parts.size();++K)
    {
        const auto& S=Parts[K];
        const auto& G=Storage[K];
        Last+=G.Indices.size();
        assert(S.NumVertices==G.Vertices.size() && S.NumIndices==G.Indices.size());
        assert(S.Vertices==G.View(1).Vertices && S.Indices==G.View(1).Indices);
        if (Panel>0)
        {
            Winding(G,0);
            assert(std::none_of(G.Vertices.begin(),G.Vertices.end(),SamaraBumpers::OriginalTrim));
        }
        if (!Panel && S.Material==1)
        {
            const double End=Id==13 ? -212.79 : -192.89;
            const auto First=std::find_if(G.Vertices.begin(),G.Vertices.end(),[](const auto& V)
            {
                return SamaraBumpers::Match(V,.74,.012) && V.Position[0]<-180.f && V.Position[2]<32.f;
            });
            assert(First!=G.Vertices.end());
            const auto From=std::find_if(G.Indices.begin(),G.Indices.end(),[&](auto Index)
                {return Index>=std::size_t(First-G.Vertices.begin());});
            assert(From!=G.Indices.end());
            Winding(G,std::size_t(From-G.Indices.begin()));
            for (auto It=First;It!=G.Vertices.end();++It)
            {
                const auto [X,Y,Z]=Vintage::Point(*It);
                assert(X>End-.01 && std::abs(Y-45.)<3.);
                if (X<End+10.) assert(Z<=30.51 && Z>24.);
            }
        }
    }
    return Last/3;
}

int main(int argc,char** argv)
{
    const fs::path Root=argc>1 ? argv[1] : "unreal/Content/PosadkaData";
    for (int Id:{2,12,13})
    {
        Surface(Id,true);
        Surface(Id,false);
        const auto Front=Check(Root,Id,2),Rear=Check(Root,Id,3);
        assert(Front+Rear<19000);
        std::cout<<"Samara "<<Id<<" front "<<Front<<", rear "<<Rear<<" triangles\n";
        Check(Root,Id,-1);
        Check(Root,Id,0);
    }
}
