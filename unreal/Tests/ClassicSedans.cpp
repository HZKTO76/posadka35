// Комплект из 15 панелей и цельный кузов проходят один и тот же конвейер.
// ./ClassicSedans [unreal/Content/PosadkaData]
#include "../Source/PosadkaBake/Private/P35ClassicSedans.h"
#include "../Source/PosadkaBake/Private/P35ClassicGlass.h"
#include "../Source/PosadkaBake/Private/P35Arch.h"
#include "../Source/PosadkaBake/Private/P35FactoryBrake.h"
#include "../Source/PosadkaBake/Private/P35Steering.h"
#include "../Source/PosadkaBake/Private/P35HeatedGlass.h"
#include "../Source/PosadkaBake/Private/P35FactoryDetails.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace
{
using namespace PosadkaBake;
namespace fs=std::filesystem;

std::vector<std::uint8_t> Read(const fs::path& File,std::vector<FSection>& Parts)
{
    std::ifstream In(File,std::ios::binary|std::ios::ate);
    assert(In);
    std::vector<std::uint8_t> Data(std::size_t(In.tellg()));
    In.seekg(0);
    assert(In.read(reinterpret_cast<char*>(Data.data()),Data.size()));
    assert(!Parse(Data,Parts));
    return Data;
}

using Coachwork::FrontTrim::Match;
using Vintage::Point;
using Counts=std::array<unsigned,27>;
// На каркасе седана остаются только два больших стекла. Задние
// боковые стёкла целиком находятся на подвижных дверях 12 и 13.
void Glazing(const FRefinedSection& Mesh,int Panel)
{
    const bool Body=Panel<=0;
    const auto& Vertices=Mesh.Vertices;
    const std::size_t Fixed=Body ? 81*(37+43) : 0;
    const std::size_t Door=33*19;
    assert(Vertices.size()==Fixed+Door*(Panel<0 ? 4 : Panel!=0));
    if (Body)
    {
        HeatedGlass::Sheet Sheet;
        for (bool Back:{false,true})
        {
            assert(Sheet.Read(Mesh,!Back));
            const auto Base=Back ? 81*37 : 0;
            const int H=Back ? 42 : 36;
            const auto Surface=Back ? ClassicGlass::Rear : ClassicGlass::Front;
            for (int J=0;J<=H;++J) for (int I=0;I<=80;++I)
            {
                const auto& V=Vertices.at(Base+J*81+I);
                const auto A=Point(V);
                const auto B=Point(Vertices.at(Base+J*81+80-I));
                assert(std::hypot(A.X-B.X,A.Y+B.Y,A.Z-B.Z)<.0001);
                const auto D=A-Surface(I/80.,double(J)/H);
                assert(D.Dot(D)<1.e-9 && V.Normal[2]>.38);
                if (Back) assert(A.X>=-127.501 && V.Normal[0]<-.55);
                else assert(A.X<=80.601 && V.Normal[0]>.55);
                // Гладкость на близком плане, в том числе возле уплотнителя.
                for (int Offset:{I ? 1 : 0,J ? 81 : 0})
                {
                    const auto& W=Vertices.at(Base+J*81+I-Offset);
                    const Coachwork::V3 N{V.Normal[0],V.Normal[1],V.Normal[2]};
                    assert(N.Dot({W.Normal[0],W.Normal[1],W.Normal[2]})>std::cos(.85*std::numbers::pi/180.));
                }
            }
        }
    }
    for (std::size_t Start=Fixed;Start<Vertices.size();Start+=Door)
    {
        const int K=Panel<0 ? 10+int((Start-Fixed)/Door) : Panel;
        for (std::size_t I=0;I<Door;++I)
        {
            const auto& V=Vertices[Start+I];
            assert(V.Normal[1]*(K%2 ? 1. : -1.)>.85);
            assert(V.Position[0]>=-102.41 && V.Position[0]<=72.41);
            assert(K<12 ? V.Position[0]>-24. : V.Position[0]<-24.);
        }
    }
}

// В точках перегиба проверяем сразу оба листа. Переднее крыло
// снимается, заднее является частью того же неподвижного каркаса.
void Shoulder(const FRefinedSection& Mesh,int Panel)
{
    for (bool Back:{false,true}) for (int S:{-1,1})
    {
        const bool Body=Panel==0;
        if (!Body && (Back || Panel!=(S>0 ? 9 : 8))) continue;
        const int Count=Back ? 2 : 3;
        for (int J=0;J<=Count;++J)
        {
            const auto P=ClassicGlass::Wing(Back,S,double(J)/Count);
            int Connected=0;
            for (std::size_t I=0;I<Mesh.Indices.size();I+=3)
            {
                bool Touch=false;
                double Along=0.;
                for (int K=0;K<3;++K)
                {
                    const auto D=Point(Mesh.Vertices.at(Mesh.Indices[I+K]))-P;
                    Touch|=D.Dot(D)<1.e-8;
                    Along+=D.X;
                }
                if (Touch && std::abs(Along)>.04) Connected|=Along>0. ? 1 : 2;
            }
            if (Back) assert(Connected==3);
            else assert(Connected==(Body ? 2 : 1));
        }
    }
}

Counts Check(const fs::path& Root,int Id,int Panel)
{
    std::vector<FSection> Parts,Wheel;
    const auto File=Panel<0 ? Root/"meshes"/"klassik.p35" : Root/"panels"/("klassik_"+std::to_string(Panel)+".p35");
    const auto Data=Read(File,Parts);
    std::vector<std::uint8_t> Trimmed;
    if (Panel<0)
    {
        const auto Reference=Read(Root/"meshes"/"saray_steering.p35",Wheel);
        assert(SplitSteering(1,Parts,Wheel,Trimmed));
    }
    FRefinedSection Trim,Arches;
    std::array<FRefinedSection,4> Brakes;
    if (Panel==0) assert(FactoryBrake::Split(1,Parts,Trim,Brakes));
    std::vector<std::vector<FVertex>> Fitted;
    Coachwork::SeatRails(1,Parts,Fitted);
    assert(Arch::Fit(1,Parts,Arches));
    std::vector<FRefinedSection> Storage;
    assert(RefineBody(Parts,Storage,6.,Arch::Detail(1)));
    assert(Coachwork::Dress(1,File.stem().string(),Parts,Storage));
    assert(Coachwork::ShapeBody(1,Storage));
    Coachwork::MarkGlass(Parts,Storage);
    assert(Coachwork::Finish(1,Parts,Storage));
    assert(Vintage::Build(Id,Panel,Parts,Storage));
    assert(FactoryDetails::Build(Id,Panel,Parts,Storage));

    const auto FixtureCount=[&]()
    {
        std::array<unsigned,2> Fixtures{};
        for (std::size_t K=0;K<Parts.size();++K)
            if (Parts[K].Material==1)
                for (const auto& V:Storage[K].Vertices)
                {
                    const auto [X,Y,Z]=Point(V);
                    if (std::abs(Y)<74.) continue;
                    if (X>166. && X<179. && Z>67. && Z<74. && Match(V,.2,.11)) ++Fixtures[0];
                    if (X> -79. && X<1. && Z>74. && Z<91. && Match(V,.59,.02)) ++Fixtures[1];
                }
        return Fixtures;
    };
    const auto Before=FixtureCount();
    assert(!ClassicSedans::Apply(9,Panel,Parts,Storage));
    assert(!ClassicSedans::Apply(Id,15,Parts,Storage));
    assert(ClassicSedans::Apply(Id,Panel,Parts,Storage));
    assert(!Parts.empty() && Parts.size()==Storage.size());
    assert(FixtureCount()==Before);
    if (Panel==8 || Panel==9) assert(Before[0]>50);
    if (Panel>=10 && Panel<=13) assert(Before[1]>50);
    assert(ClassicGlass::Apply(Id,Panel,Parts,Storage));
    Counts Group{};
    int Bars=0,Marker=0,Upper=0,Glass=0,Prisms=0;
    double MinZ=200.,MaxZ=0.;
    for (std::size_t K=0;K<Parts.size();++K)
    {
        const auto& B=Storage[K];
        const auto& Part=Parts[K];
        const auto Mat=Part.Material;
        assert(!Group.at(Mat) && Part.NumIndices && Part.NumVertices && Part.NumIndices%3==0);
        const auto View=B.View(Mat);
        assert(View.Vertices==Part.Vertices && View.Indices==Part.Indices);
        assert(View.NumVertices==Part.NumVertices && View.NumIndices==Part.NumIndices);
        Group[Mat]=Part.NumIndices/3;
        if (Mat==2) Glazing(B,Panel);
        if (Mat==17) Shoulder(B,Panel);
        for (const auto& V:B.Vertices)
        {
            const auto [X,Y,Z]=Point(V);
            assert(std::isfinite(X+Y+Z+V.UV[0]+V.UV[1]));
            assert(std::abs(std::hypot(V.Normal[0],V.Normal[1],V.Normal[2])-1.)<.0001);
            if (Mat==1)
            {
                // Боковой молдинг 2106 не должен возвращаться поверх новых выштамповок.
                assert(!(std::abs(Y)>78. && Z>72.5 && Z<75.1 && Match(V,.46,.02)));
                if (std::abs(Y)<67. && Z>40. && Z<49. && Match(V,.23,.86)) ++Bars;
                if (X>195. && std::abs(Y)>62. && Match(V,.21,.15)) ++Marker;
                if ((Panel==5 || Panel==6) && Match(V,.14,.39))
                {
                    // Рёбра под линзой не должны пересекать стекло или эмиттер.
                    const auto Base=ClassicSedans::Mask{Id==11}(Y,Z,0.,Vintage::Light);
                    const double D=X-Base.Position[0];
                    const double T=std::abs(std::abs(Y)-54.37)/15.84,H=std::abs(Z-66.9)/8.14;
                    const double Edge=Coachwork::Step(.02,.18,1.-std::max(T,H));
                    assert(D>2.07 && D<2.22+Edge*(.27+.18*(1.-H*H)));
                    ++Prisms;
                }
            }
            if (Mat==3) assert(X>199. && std::abs(Y)>39. && std::abs(Y)<62.);
            if (Mat==4) assert(X< -195. && std::abs(Y)>39. && Z>73.4 && Z<81.);
            if (Mat==5)
            {
                if (X>0.) assert(std::abs(Y)>38. && std::abs(Y)<71.);
                else assert(std::abs(Y)>39. && std::abs(Y)<72.);
            }
            if (Mat==18 && X>0.) assert(Z>(Id==11 ? 39. : 29.) && X>213.);
            if (Mat==2) ++Glass;
            if (Panel==7)
            {
                MinZ=std::min(Z,MinZ);
                MaxZ=std::max(Z,MaxZ);
                if (Match(V,.22,.69) && Z>76.) ++Upper;
            }
        }
        for (std::size_t J=0;J<B.Indices.size();J+=3)
        {
            const auto& A=B.Vertices.at(B.Indices[J]);
            const auto& D=B.Vertices.at(B.Indices[J+1]);
            const auto& E=B.Vertices.at(B.Indices[J+2]);
            const auto Face=(Point(E)-Point(A)).Cross(Point(D)-Point(A));
            assert(Face.Dot(Face)>1.e-17);
            for (const auto* V:{&A,&D,&E})
                assert(Face.Dot({V->Normal[0],V->Normal[1],V->Normal[2]})>0.);
        }
    }
    if (Panel==7)
    {
        if (Id==11) assert(MaxZ>81. && MinZ<56. && Upper>60);
        else assert(MaxZ<77. && MinZ>57. && !Upper);
    }
    if (Panel==2 || Panel==3) assert((Bars>100)==(Id==10));
    if (Panel==5 || Panel==6) assert(Prisms>1000 && Marker>80 && Group[3]>500 && Group[5]>4000);
    if (Panel==0) assert(Group[4] && Group[5] && Glass==81*(37+43));
    if (Panel>=10 && Panel<=13) assert(Glass==33*19);
    return Group;
}
}

int main(int argc,char** argv)
{
    const fs::path Root=argc>1 ? argv[1] : "unreal/Content/PosadkaData";
    for (int Id:{10,11})
    {
        const auto Full=Check(Root,Id,-1);
        Counts Split{};
        for (int K=0;K<15;++K)
        {
            const auto Part=Check(Root,Id,K);
            for (unsigned I=0;I<Part.size();++I) Split[I]+=Part[I];
        }
        for (unsigned Mat:{3,4,5,18}) assert(Full[Mat] && Full[Mat]==Split[Mat]);
    }
    std::cout<<"2105/2107: two bodies, 30 panels, glazing, lamps, grille, buffers and normals OK\n";
}
