#include "../Source/PosadkaBake/Private/P35SamaraDoors.h"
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

static unsigned Check(const fs::path& Root,int Id,int Panel)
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
    using namespace SamaraDoors;
    const auto It=std::find_if(Parts.begin(),Parts.end(),[](const FSection& S){return S.Material==1;});
    if (Panel==4)
    {
        assert(Apply(Id,Panel,Parts,Storage));
        return 0;
    }
    assert(It!=Parts.end());
    const auto Index=std::size_t(It-Parts.begin());
    const auto& S=Storage.at(Index);
    auto Original=S;
    const auto Window=std::find_if(Parts.begin(),Parts.end(),[](const FSection& P){return P.Material==2;});
    const auto* GlassBefore=Window==Parts.end() ? nullptr : Window->Vertices;
    const auto Old=[&](const FVertex& V)
        {return OriginalHandle(V) || OriginalMirror(V,Id==13) || OriginalSeal(V,Id==12);};
    if (Panel<=0 || (Panel>=10 && Panel<=13)) Vintage::Remove(Original,Old);
    if (!Apply(Id,Panel,Parts,Storage)) { std::cerr<<"Apply "<<Id<<" / "<<Panel<<'\n'; std::abort(); }
    if (Panel>0 && (Panel<10 || Panel>13))
    {
        assert(Original.Indices==S.Indices);
        return 0;
    }
    assert(Window!=Parts.end() && GlassBefore==Window->Vertices);
    assert(It->Vertices==S.View(1).Vertices && It->Indices==S.View(1).Indices);
    unsigned Belt=0;
    for (std::size_t K=0;K<Original.Vertices.size();++K)
    {
        const auto& V=S.Vertices.at(K);
        if (Match(V,Strap.Rough,Strap.Metal))
        {
            const auto P=Point(V);
            const auto Base=Point(Original.Vertices.at(K));
            assert(P.X==Base.X && P.Z==Base.Z);
            assert(std::abs(P.Y)<=std::abs(Base.Y));
            if (P.Z>117.)
            {
                // Верхняя ветвь проходит за B-стойкой, в том числе у седана.
                assert(std::abs(P.Y)<(Id==13 ? 65.6 : 63.));
                ++Belt;
            }
        }
        if (Old(V))
        {
            const auto [X,Y,Z]=Point(V);
            std::cerr<<"remnant "<<Id<<' '<<Panel<<' '<<X<<' '<<Y<<' '<<Z<<" UV "<<V.UV[0]<<' '<<V.UV[1]<<'\n';
            std::abort();
        }
    }
    assert((Belt>12)==(Panel<=0));
    assert(S.Indices.size()>Original.Indices.size());
    const bool Front=Panel==10 || Panel==11;
    unsigned Locks=0,Glass=0,Grips=0,FeltStrip=0;
    double MaxY=0.;
    for (std::size_t N=Original.Vertices.size();N<S.Vertices.size();++N)
    {
        const auto& V=S.Vertices[N];
        const auto [X,Y,Z]=Point(V);
        if (Panel>=10) assert((Panel%2 ? Y : -Y)>49.);
        assert(std::isfinite(X+Y+Z));
        MaxY=std::max(MaxY,std::abs(Y));
        if (Match(V,.047,.975)) {assert(X>55. && X<90. && Z>90. && Z<111.); ++Glass;}
        if (Match(V,.21,.77)) ++Locks;
        if (Match(V,.44,.065) && Z<90.) ++Grips;
        if (Match(V,.72,.01) && Z>95.) ++FeltStrip;
        assert(std::abs(std::hypot(V.Normal[0],V.Normal[1],V.Normal[2])-1.)<.0001);
    }
    assert((Locks>100)==(Panel<0 || Front));
    assert((Glass>100)==(Panel<0 || Front));
    assert((Grips>100)==(Panel<0 || Front || (Panel>=12 && Id!=12)));
    assert(FeltStrip>50);
    if (Panel<0 || Front)
    {
        std::cout<<"ID "<<Id<<" panel "<<Panel<<" |Y|max "<<MaxY<<std::endl;
        assert(std::abs(MaxY-(Id==13 ? 96.6 : 94.7))<.0001);
    }
    for (std::size_t K=Original.Indices.size();K<S.Indices.size();K+=3)
    {
        const auto A=Point(S.Vertices.at(S.Indices.at(K)));
        const auto Normal=(Point(S.Vertices.at(S.Indices.at(K+2)))-A).Cross(Point(S.Vertices.at(S.Indices.at(K+1)))-A);
        assert(Normal.Dot(Normal)>1.e-16);
        for (unsigned J=0;J<3;++J)
        {
            const auto& V=S.Vertices.at(S.Indices.at(K+J));
            if (!(Normal.Dot({V.Normal[0],V.Normal[1],V.Normal[2]})>0.))
            {
                const auto [X,Y,Z]=Point(V);
                std::cerr<<"fold "<<Id<<' '<<Panel<<" at "<<X<<" "<<Y<<" "<<Z<<" UV "<<V.UV[0]<<' '<<V.UV[1]<<'\n';
                std::abort();
            }
        }
    }
    return unsigned(S.Indices.size()-Original.Indices.size());
}

// Заднее окно 2108 проходит через две панели. Торцы всего профиля
// уплотнителя должны совпасть и у крыши, и на поясной линии.
static void CheckQuarter(int Side)
{
    FRefinedSection Door,Fixed;
    const SamaraDoors::Opening Frame{12,Side,WindowFrame::Profiles[2]};
    SamaraDoors::Seal(Door,Frame,1);
    SamaraDoors::Seal(Fixed,Frame,2);
    const auto Row=[](const FRefinedSection& G)
        { return std::max(G.Indices.at(1),G.Indices.at(2)); };
    const auto A=Row(Door),B=Row(Fixed);
    assert(A>2 && B>2 && Door.Vertices.size()/A==Fixed.Vertices.size()/B);
    for (std::size_t I=0;I<Door.Vertices.size()/A;++I)
        for (bool Roof:{false,true})
        {
            const auto P=Vintage::Point(Door.Vertices.at(I*A+(Roof ? A-1 : 0)));
            const auto Q=Vintage::Point(Fixed.Vertices.at(I*B+(Roof ? 0 : B-1)));
            assert((P-Q).Dot(P-Q)<1.e-8);
        }
}

int main(int argc,char** argv)
{
    for (int Side:{-1,1}) CheckQuarter(Side);
    const fs::path Root=argc>1 ? argv[1] : "unreal/Content/PosadkaData";
    for (int Id:{2,12,13})
    {
        const auto Whole=Check(Root,Id,-1);
        unsigned Split=0;
        for (int Panel=0;Panel<=14;++Panel) Split+=Check(Root,Id,Panel);
        assert(Whole==Split);
    }
    std::cout<<"SamaraDoors: 3 bodies, 45 panels, mirrors, locks and seals OK\n";
}
