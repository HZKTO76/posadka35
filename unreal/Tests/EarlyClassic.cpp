// c++ -std=c++20 -O2 unreal/Tests/EarlyClassic.cpp -o EarlyClassic
// Геометрия штатной сборки в гараже, трафике и после отделения панелей.
#include "../Source/PosadkaBake/Private/P35EarlyClassic.h"
#include "../Source/PosadkaBake/Private/P35EstateGlass.h"
#include "../Source/PosadkaBake/Private/P35FactoryBrake.h"
#include "../Source/PosadkaBake/Private/P35Steering.h"
#include "../Source/PosadkaBake/Private/P35Arch.h"
#include "../Source/PosadkaBake/Private/P35RoofRack.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>

namespace
{
using namespace PosadkaBake;
namespace fs=std::filesystem;
using Vertices=std::vector<FRefinedSection>;
struct Source
{
    std::vector<std::uint8_t> Bytes;
    std::vector<FSection> Parts;
    explicit Source(const fs::path& Path)
    {
        std::ifstream File(Path,std::ios::binary);
        assert(File);
        Bytes.assign(std::istreambuf_iterator<char>(File),{});
        assert(!Parse(Bytes,Parts));
    }
};

// Одни и те же проверяемые узлы обязаны остаться на своём месте
// в цельном кузове, при разборке машины и на отдельных деталях тюнинга.
void InspectMesh(int Id,int Panel,std::string_view Name,const std::vector<FSection>& P,const Vertices& Storage)
{
    const bool Full=Panel<0;
    const bool Stock=!Id && Name!="saray_tuned";
    unsigned Lamps=0,Stop=0,Amber=0,Reverse=0,Fairings=0,Mud=0,Glass=0,Needles=0;
    unsigned Pipe=0,Diffuser=0;
    double GripMin=0.,GripMax=-200.;
    assert(P.size()==Storage.size());
    for (std::size_t K=0;K<P.size();++K)
    {
        const auto& S=P[K];
        const auto& Mesh=Storage[K];
        assert(S.NumVertices==Mesh.Vertices.size() && S.NumVertices);
        assert(S.NumIndices==Mesh.Indices.size() && S.NumIndices && S.NumIndices%3==0);
        const auto Fresh=Mesh.View(S.Material);
        assert(S.Vertices==Fresh.Vertices && S.Indices==Fresh.Indices);
        for (const auto& V:Mesh.Vertices)
        {
            const auto [X,Y,Z]=Vintage::Point(V);
            assert(std::abs(X)<226. && std::abs(Y)<110. && Z<195. && Z>0.);
            const double L=std::hypot(V.Normal[0],V.Normal[1],V.Normal[2]);
            assert(std::abs(L-1.)<.001 || L<.00001);
            const auto Side=1u<<(Y>0.);
            if (S.Material==1 && X< -50. && Z>80. && Z<87. && std::abs(Y)>79. &&
                EarlyClassic::Match(V,.68,.01))
            {
                GripMin=std::min(GripMin,X);
                GripMax=std::max(GripMax,X);
            }
            const unsigned Colour=V.Color[0]*65536u+V.Color[1]*256u+V.Color[2];
            if (S.Material==1 && Z<11. && Z>=9. && X< -146. && X> -158. &&
                Colour==EarlyClassic::Gasket.RGB) Mud|=Side;
            if (S.Material==1 && Colour==0xe23e0b && X>44. && X<50. && Z>80. && Z<98.) ++Needles;
            if (S.Material==1 && X< -195. && std::abs(Y)>36.)
            {
                if (Colour==EarlyClassic::Orange.RGB) Amber|=Side;
                if (Colour==EarlyClassic::Reverse.RGB) Reverse|=Side;
            }
            if (S.Material==1 && Colour==EarlyClassic::Gasket.RGB && std::abs(Y)>86. &&
                std::abs(X)>170. && Z>37. && Z<52.) Fairings|=1u<<(X>0.);
            if (S.Material==4)
            {
                assert(X< -195. && std::abs(Y)>37. && std::abs(Y)<71.);
                if (Id) assert(Z>66. && Z<79.);
                else assert(Z>78. || Z<66.);
                Stop|=Side;
            }
            if (S.Material==3 && X>190. && Z>58. && Z<77.)
            {
                if (Id) Lamps|=1u<<((Y>0. ? 2 : 0)+(std::abs(Y)>53.));
                else Lamps|=Side;
            }
            if (S.Material==5 && X>190.) Glass|=Side;
            if (Stock && S.Material==1 && X>213.59 && std::abs(Y)<26. && Z>38. && Z<49.)
                assert(Colour!=EarlyClassic::Gasket.RGB);
            if (Stock && S.Material==1 && X>200. && Colour==0x060606 &&
                EarlyClassic::Match(V,.51,0.)) assert(Z>31.);
            if (Stock && S.Material==1 && X< -209. && Z<27. && std::abs(Y)>38.)
                Pipe|=Side;
            if (Stock && S.Material==1 && X< -192. && Z<34. && Colour==0x040404 &&
                EarlyClassic::Match(V,.30,0.))
            {
                assert(Z>24.5);
                Diffuser|=Side;
            }
        }
        for (std::size_t J=0;J<Mesh.Indices.size();J+=3)
        {
            const auto& A=Mesh.Vertices.at(Mesh.Indices[J]);
            const auto& B=Mesh.Vertices.at(Mesh.Indices[J+1]);
            const auto& C=Mesh.Vertices.at(Mesh.Indices[J+2]);
            const bool Corner=Id && S.Material==17 && std::abs(A.Position[0])>169. && A.Position[2]<40.;
            if (!Corner && !(Id && Panel>=5 && Panel<=7) && S.Material!=4 &&
                !(S.Material==5 && A.Position[0]<-190.)) continue;
            const auto N=(Vintage::Point(B)-Vintage::Point(A)).Cross(Vintage::Point(C)-Vintage::Point(A));
            for (const auto* T:{A.Normal,B.Normal,C.Normal}) assert(N.Dot({T[0],T[1],T[2]})<0.);
        }
    }
    // Вытяжка пояса меняет ширину штамповки, но не размеры корпуса ручки.
    if (Panel==12 || Panel==13)
    {
        assert(GripMax< -72. && GripMin> -89.);
        assert(std::abs(GripMax-GripMin-15.88)<.02);
    }
    const bool Tail=Full || Panel==15 || (!Panel && (Id || Name=="saray_0"));
    assert(Stop==(Tail ? 3u : 0u));
    if (Tail) assert(Amber==3 && Reverse==3);
    assert(Mud==(Panel<=0 ? 3u : 0u));
    if (Stock)
    {
        assert(Pipe==((Full || Name=="saray_0" || Panel==16) ? 2u : 0u));
        assert(Diffuser==((Full || Name=="saray_3" || Panel==17) ? 3u : 0u));
    }
    if (Id && Panel<=0) assert(Needles>=24);
    if (Stock && (Full || Panel==2 || Panel==3))
        assert(Fairings==(Full ? 3u : Panel==2 ? 2u : 1u));
    const unsigned Expected=Full ? 3u : Panel==5 ? 1u : Panel==6 ? 2u : 0u;
    assert(Glass==Expected);
    assert(Lamps==(Id ? ((Expected&1 ? 3u : 0u)|(Expected&2 ? 12u : 0u)) : Expected));
}

void Inspect(const fs::path& Data,int Id,int Panel,bool Traffic,
             std::string Name="",bool Workshop=false)
{
    const std::string Key=Id ? "klassik" : "saray";
    if (Name.empty()) Name=Panel<0 ? Key : Key+"_"+std::to_string(Panel);
    Source Body(Data/(Panel<0 || Workshop ? "meshes" : "panels")/(Name+".p35"));
    auto& P=Body.Parts;
    std::vector<std::uint8_t> Trim;
    FRefinedSection Chassis,Rack,Arches;
    std::array<FRefinedSection,4> Hubs;
    if (Id && Panel<0)
    {
        const Source Steering(Data/"meshes"/"saray_steering.p35");
        assert(SplitSteering(Id,P,Steering.Parts,Trim));
    }
    if (Id && !Panel) assert(FactoryBrake::Split(Id,P,Chassis,Hubs));
    std::vector<std::vector<FVertex>> Fitted;
    Coachwork::SeatRails(Id,P,Fitted);
    if (Id) assert(Arch::Fit(Id,P,Arches));
    if (!Id && Panel<=0) assert(RoofRack::Fit(P,Rack));
    Vertices Storage;
    assert(RefineBody(P,Storage,Traffic ? Refinement::LimitCM : 6.,Arch::Detail(Traffic ? 0 : Id)));
    assert(Coachwork::Dress(Id,Name,P,Storage));
    assert(Coachwork::ShapeBody(Id,Storage));
    assert(Coachwork::Finish(Id,P,Storage));
    Coachwork::MarkGlass(P,Storage);
    if (Panel<15) assert(FactoryDetails::Build(Id,!Id && !Panel ? -1 : Panel,P,Storage));
    if (!EarlyClassic::Apply(Id,Panel,P,Storage))
    {
        std::cerr<<Name<<" failed "<<Panel<<std::endl;
        std::abort();
    }
    if (Id) assert(ClassicGlass::Apply(Id,Panel,P,Storage));
    else if (Panel<15) assert(EstateGlass::Apply(Panel,P,Storage));
    if (Panel<=0 || (Panel>=10 && Panel<=13) || (!Id && Panel==14))
    {
        const auto It=std::find_if(P.begin(),P.end(),[](const auto& Section){return Section.Material==2;});
        assert(It!=P.end());
        const auto& Pane=Storage[It-P.begin()];
        HeatedGlass::Sheet Sheet;
        assert(Sheet.Read(Pane,true)==(Panel<=0));
        assert(Sheet.Read(Pane)==(Id ? Panel<=0 : Panel<0 || Panel==14));
        const unsigned Doors=Panel<0 ? 4u : Panel>=10 && Panel<=13;
        const unsigned Fixed=Id ? 81*(37+43) : 81*37+2*37*19;
        assert(Pane.Vertices.size()==(Panel<=0 ? Fixed : 0)+(!Id && (Panel<0 || Panel==14) ? 81*37 : 0)+
            Doors*(Id ? 33 : 37)*19);
        for (const auto& V:Pane.Vertices)
        {
            const auto [X,Y,Z]=Vintage::Point(V);
            assert(Z>=94.89 && Z<141.);
            if (std::abs(V.Normal[1])>.8)
            {
                assert(Y*V.Normal[1]>45.);
                if (Panel==12 || Panel==13) assert(X< -23.95 && X> -102.7);
                if (!Panel) assert(!Id && X<=-104. && X> -188.);
                continue;
            }
            const auto F=Id ? (X>0. ? ClassicGlass::Front : ClassicGlass::Rear) :
                              (X>0. ? EstateGlass::Front : EstateGlass::Rear);
            const auto Delta=Vintage::Point(V)-F(V.UV[0]-2.,V.UV[1]);
            assert(Delta.Dot(Delta)<2.e-9);
        }
    }
    InspectMesh(Id,Panel,Name,P,Storage);
}
}
int main(int Argc,char** Argv)
{
    const fs::path Root=Argc>1 ? Argv[1] : "unreal/Content/PosadkaData";
    for (int Id:{0,1})
        for (int Panel=-1;Panel<15;++Panel) Inspect(Root,Id,Panel,false);
    Inspect(Root,1,-1,true);
    Inspect(Root,0,-1,false,"saray_tuned");
    Inspect(Root,0,0,false,"saray_base",true);
    Inspect(Root,0,2,false,"mod_fbumper_0",true);
    Inspect(Root,0,3,false,"mod_rbumper_0",true);
    Inspect(Root,0,15,false,"mod_taillight_0",true);
    Inspect(Root,0,16,false,"mod_exhaust_0",true);
    Inspect(Root,0,17,false,"mod_diffuser_0",true);
    constexpr const char* Workshop[]={"base","hood","","","","lampL","lampR","grille",
        "wingL","wingR","doorFL","doorFR","doorRL","doorRR","boot"};
    for (int I=0;I<15;++I)
        if (*Workshop[I]) Inspect(Root,0,I,false,"saray_"+std::string(Workshop[I]));
    std::cout<<"2104 and 2106 panels / drive / workshop OK\n";
}
