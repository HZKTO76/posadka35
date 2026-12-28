#include "../Source/PosadkaBake/Private/P35Tico.h"
#include "../Source/PosadkaBake/Private/P35Coachwork.h"
#include "../Source/PosadkaBake/Private/P35Arch.h"
#include "../Source/PosadkaBake/Private/P35FactoryBrake.h"
#include "../Source/PosadkaBake/Private/P35Steering.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>

using namespace PosadkaBake;
namespace fs=std::filesystem;
using Niva::Vec;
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

static std::size_t Inspect(const fs::path& Root,int Panel)
{
    std::vector<FSection> Parts,Steering;
    const auto File=Panel<0 ? Root/"meshes"/"klin.p35" : Root/"panels"/("klin_"+std::to_string(Panel)+".p35");
    const auto Bytes=Read(File,Parts);
    std::vector<uint8_t> Trimmed;
    if (Panel<0)
    {
        const auto Wheel=Read(Root/"meshes"/"saray_steering.p35",Steering);
        assert(SplitSteering(2,Parts,Steering,Trimmed));
    }
    FRefinedSection Body,Arches;
    std::array<FRefinedSection,4> Hubs;
    if (!Panel) assert(FactoryBrake::Split(2,Parts,Body,Hubs));
    std::vector<std::vector<FVertex>> Fitted;
    Coachwork::SeatRails(2,Parts,Fitted);
    assert(Arch::Fit(2,Parts,Arches));
    std::vector<FRefinedSection> Storage;
    assert(RefineBody(Parts,Storage,6.,Arch::Detail(2)));
    assert(Coachwork::Dress(2,File.stem().string(),Parts,Storage));
    assert(Coachwork::ShapeBody(2,Storage));
    Coachwork::MarkGlass(Parts,Storage);
    assert(Coachwork::Finish(2,Parts,Storage));
    assert(!Tico::Build(15,Parts,Storage));
    assert(Tico::Build(Panel,Parts,Storage));
    assert(!Parts.empty() && Parts.size()==Storage.size());
    std::size_t Triangles=0;
    std::array<unsigned,19> Counts{};
    Vec Min{300,300,300},Max{-300,-300,-300};
    double ArchDistance=100.;
    double Sill=300.,Header=0.,Edge=0.;
    for (std::size_t K=0;K<Parts.size();++K)
    {
        const auto& S=Parts[K];
        const auto& G=Storage[K];
        assert(!Counts.at(S.Material) && !G.Indices.empty() && G.Indices.size()%3==0);
        Counts[S.Material]=S.NumVertices;
        assert(S.NumVertices==G.Vertices.size() && S.NumIndices==G.Indices.size());
        assert(S.Vertices==G.View(S.Material).Vertices && S.Indices==G.View(S.Material).Indices);
        Triangles+=G.Indices.size()/3;
        for (std::size_t I=0;I<G.Indices.size();I+=3)
        {
            const auto V=[&](int J){return G.Vertices.at(G.Indices[I+J]);};
            const auto A=Niva::Point(V(0));
            const auto Face=(Niva::Point(V(2))-A).Cross(Niva::Point(V(1))-A);
            assert(Face.Dot(Face)>1.e-13);
            for (int J=0;J<3;++J)
            {
                const auto P=V(J);
                const auto& N=P.Normal;
                assert(Face.Dot(Vec{N[0],N[1],N[2]})>0.);
            }
        }
        for (const auto& V:G.Vertices)
        {
            const auto [X,Y,Z]=Niva::Point(V);
            Min={std::min(Min.X,X),std::min(Min.Y,Y),std::min(Min.Z,Z)};
            Max={std::max(Max.X,X),std::max(Max.Y,Y),std::max(Max.Z,Z)};
            assert(std::isfinite(X+Y+Z+V.UV[0]+V.UV[1]));
            const auto& N=V.Normal;
            assert(std::abs(std::hypot(N[0],N[1],N[2])-1.)<.01);
            if (S.Material==2)
            {
                assert(V.UV[0]>=2.f && V.UV[0]<=3.f);
                Sill=std::min(Sill,Z);
                Header=std::max(Header,Z);
                Edge=std::max(Edge,std::abs(Y));
                if (Panel==14) assert(X< -140. && std::abs(Y)<52.);
            }
            if (S.Material==4) assert(X< -158. && std::abs(Y)>54. && Z>69. && Z<82.);
            if (S.Material==3) assert(X>150. && std::abs(Y)>32. && Z>56. && Z<69.);
            if (std::abs(Y)>51.5)
            {
                const double D=std::hypot(X-(X>0 ? Tico::FH : Tico::RH),Z-Tico::AZ);
                if (S.Material==17) ArchDistance=std::min(ArchDistance,D);
                if (Panel!=4 && Panel>=0) assert(D>28.);
            }
            if (Panel>=8 && Panel<=13) assert(Panel%2 ? Y>0. : Y<0.);
        }
    }
    assert(Min.X>=-167. && Max.X<=167. && Min.Z>11.9 && Max.Z<=139.5);
    assert(Counts[1]);
    if (Panel<=0)
    {
        assert(Counts[4] && Counts[5] && Counts[2] && Counts[17]);
        assert(std::abs(Max.Z-139.5)<.01);
    }
    if (Panel<=0 || Panel==8 || Panel==9) assert(std::abs(ArchDistance-Tico::Opening)<.01);
    if (Panel<0 || Panel==5 || Panel==6) assert(Counts[3] && Counts[5]);
    if (Panel>=10)
    {
        assert(Counts[17] && Counts[2]);
        assert(Sill>90. && Sill<92.);
        if (Panel==14) assert(Header-Sill>39. && Edge>51.);
        else assert(Header-Sill>36. && Header-Sill<38. && Edge>65.);
    }
    if (Panel==3 || Panel==2) assert(Counts[18]);
    if (Panel==3) assert(Counts[5]);
    if (Panel<0) assert(std::abs(Max.X-Min.X-334.)<.1);
    return Triangles;
}

static void Apertures()
{
    using namespace Tico;
    for (int S:{-1,1})
    {
        for (int I=0;I<=100;++I)
        {
            const double T=I/100.;
            const auto Fixed=Body::SideGlass(S,3,1.,T,-1.,0.);
            const auto Door=Body::SideGlass(S,2,0.,T,-1.,0.);
            assert(std::abs(Door.X-Fixed.X-.36)<1.e-6);
            assert(std::abs(Fixed.Y-Door.Y)<1.e-6 && Fixed.Z==Door.Z);
            assert(std::abs(.5*(Fixed.X+Door.X)-Post(Waist)-12.2*T)<1.e-6);
            for (bool Back:{false,true})
            {
                const auto P=Body::SideGlass(S,Back ? 3 : 1,Back ? 0. : 1.,T,-1.,0.);
                const auto D=P-Tico::Screen(Back,S,T);
                assert(D.Dot(D)<1.e-10);
                const auto Top=Body::GlassPoint(Back,T,1.,-1.,0.);
                if (Back) assert(Top.X<HatchX-.1);
                else assert(std::abs(Top.X-HeaderX)<1.e-6);
            }
            const auto Bottom=Body::GlassPoint(true,T,0.,-1.,0.);
            const auto Delta=Bottom-Body::EndPoint(true,(T*2.-1.)*54.92,Waist);
            assert(Delta.Dot(Delta)<1.e-10);
        }
    }
}

int main(int argc,char** argv)
{
    Apertures();
    const fs::path Root=argc>1 ? argv[1] : "unreal/Content/PosadkaData";
    std::size_t Total=0;
    for (int Panel=0;Panel<15;++Panel) Total+=Inspect(Root,Panel);
    assert(Total==Inspect(Root,-1));
    std::cout<<"Tico SX 1998, 15 panels, "<<Total<<" triangles, arches, glazing, lights and winding OK\n";
}
