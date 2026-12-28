// Сквозной тест штатного torp.p35 и пятнадцати панелей без редактора.
#include "../Source/PosadkaBake/Private/P35Lanos.h"
#include "../Source/PosadkaBake/Private/P35Arch.h"
#include "../Source/PosadkaBake/Private/P35FactoryBrake.h"
#include "../Source/PosadkaBake/Private/P35Steering.h"
#include "../Source/Posadka35/PosadkaLineup.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace
{
using namespace PosadkaBake;
using Niva::Vec;
using Niva::Point;
namespace fs=std::filesystem;

std::vector<std::uint8_t> Read(const fs::path& File,std::vector<FSection>& Parts)
{
    std::ifstream In(File,std::ios::binary|std::ios::ate);
    assert(In);
    std::vector<std::uint8_t> Buffer(std::size_t(In.tellg()));
    In.seekg(0);
    assert(In.read(reinterpret_cast<char*>(Buffer.data()),Buffer.size()));
    assert(!Parse(Buffer,Parts));
    return Buffer;
}

using Skins=std::array<std::vector<Vec>,15>;
using Counts=std::array<unsigned,27>;

// Заднее крыло и стойка запекаются отдельными участками сетки.
// Проверяем совпадение пар позиций и нормалей, а также сам профиль.
// Одинаковые нормали сами по себе могли бы скрыть перелом металла.
void CheckQuarter(const FRefinedSection& Metal)
{
    using namespace Lanos;
    for (int S:{-1,1}) for (int I=0;I<=86;++I)
    {
        const double X=I<=64 ? -End+I : std::lerp(BackHub,C-Gap,(I-64.)/22.);
        const Vec P=Shell::Skin(S,X,Waist);
        Vec Normal{};
        int Found=0;
        for (const auto& V:Metal.Vertices)
        {
            const Vec Off=Point(V)-P;
            if (Off.Dot(Off)>1.e-8) continue;
            Vec N{V.Normal[0],V.Normal[1],V.Normal[2]};
            if (Found++) assert(N.Dot(Normal)>.999999);
            Normal=N;
        }
        assert(Found>=2);
        const auto Below=P-Shell::Skin(S,X,Waist-.01);
        const double Q=(C-X)/(C+End);
        const double X1=std::lerp(Shell::BackCut(.0002),Shell::Post(true,.0002),Q);
        const auto Above=Shell::Upper(S,X1,.0002)-P;
        assert(std::abs(Below.Unit().Dot(Normal))<.006);
        assert(std::abs(Above.Unit().Dot(Normal))<.006);
    }
}

Counts Check(const fs::path& Root,int Panel,Skins& Mesh)
{
    std::vector<FSection> Parts,Wheel;
    const auto File=Panel<0 ? Root/"meshes"/"torp.p35" : Root/"panels"/("torp_"+std::to_string(Panel)+".p35");
    const auto Data=Read(File,Parts);
    std::vector<std::uint8_t> Trimmed;
    if (Panel<0)
    {
        const auto Reference=Read(Root/"meshes"/"saray_steering.p35",Wheel);
        assert(SplitSteering(3,Parts,Wheel,Trimmed));
    }
    FRefinedSection Trim,Arches;
    std::array<FRefinedSection,4> Brakes;
    if (Panel==0) assert(FactoryBrake::Split(3,Parts,Trim,Brakes));
    std::vector<std::vector<FVertex>> Fitted;
    Coachwork::SeatRails(3,Parts,Fitted);
    assert(Arch::Fit(3,Parts,Arches));
    std::vector<FRefinedSection> Storage;
    assert(RefineBody(Parts,Storage,6.,Arch::Detail(3)));
    assert(Coachwork::Dress(3,File.stem().string(),Parts,Storage));
    assert(Coachwork::ShapeBody(3,Storage));
    Coachwork::MarkGlass(Parts,Storage);
    assert(Coachwork::Finish(3,Parts,Storage));
    assert(!Lanos::Build(-2,Parts,Storage));
    assert(!Lanos::Build(15,Parts,Storage));
    assert(Lanos::Build(Panel,Parts,Storage));
    assert(!Parts.empty() && Parts.size()==Storage.size());
    Counts Count{};
    Vec Lo{300.,300.,300.},Hi{-300.,-300.,-300.};
    double Width=0.;
    for (std::size_t I=0;I<Parts.size();++I)
    {
        const auto& M=Storage[I];
        const auto& S=Parts[I];
        assert(!Count.at(S.Material) && S.NumIndices && S.NumVertices && S.NumIndices%3==0);
        Count[S.Material]=S.NumIndices/3;
        assert(M.View(S.Material).Vertices==S.Vertices && M.View(S.Material).Indices==S.Indices);
        assert(M.Vertices.size()==S.NumVertices && M.Indices.size()==S.NumIndices);
        if (Panel==0 && S.Material==17) CheckQuarter(M);
        for (const auto& V:M.Vertices)
        {
            const auto [X,Y,Z]=Point(V);
            assert(std::isfinite(X+Y+Z+V.UV[0]+V.UV[1]));
            assert(std::abs(std::hypot(V.Normal[0],V.Normal[1],V.Normal[2])-1.)<.001);
            Lo={std::min(Lo.X,X),std::min(Lo.Y,Y),std::min(Lo.Z,Z)};
            Hi={std::max(Hi.X,X),std::max(Hi.Y,Y),std::max(Hi.Z,Z)};
            if (S.Material==17)
            {
                if (Panel>=0) Mesh.at(Panel).push_back({X,Y,Z});
                if (Z<95.) Width=std::max(Width,std::abs(Y));
            }
            if (std::abs(Y)>57. && Z<65.)
                assert(std::hypot(X-(X>0 ? 119. : -133.),Z-28.08)>33.49);
            if (S.Material==2) assert(V.UV[0]>=2.f && V.UV[0]<=3.f && Z>95.);
            if (S.Material==3) assert(X>180. && std::abs(Y)>32. && Z>53. && Z<71.);
        }
        assert(Lo.X>=-203.71 && Hi.X<=203.71 && Lo.Z>13.9 && Hi.Z<=143.21);
        for (const auto J:M.Indices) assert(J<S.NumVertices);
    }
    if (Panel<0)
    {
        assert(std::abs(Hi.X-Lo.X-407.4)<.01);
        assert(std::abs(2.*Width-167.8)<.01);
        assert(std::abs(Hi.Z-143.2)<.01);
    }
    if (Panel==0 || Panel==4) assert(Count[1]>4000);
    if (Panel>=0)
    {
        if (Panel<=3 || Panel>=8) assert(Count[17]);
        assert(bool(Count[2])==(Panel==0 || Panel>=10));
        assert(bool(Count[3])==(Panel==5 || Panel==6));
        assert(bool(Count[4])==(Panel==0 || Panel==14));
        assert(bool(Count[18])==(Panel==2 || Panel==14));
    }
    return Count;
}

void CheckMetal(const Skins& Mesh)
{
    using Car=Lanos::Shell;
    const auto Find=[&](int K,Vec P)
    {
        return std::any_of(Mesh[K].begin(),Mesh[K].end(),[&](Vec Q)
            {return (P-Q).Dot(P-Q)<1.e-6;});
    };
    // У лобового стекла общий край с крышей. По трём сторонам
    // подвижной двери оставлен зазор между отгибом и проёмом.
    const auto Hatch=[&](double U,double T)
    {
        const auto Fixed=Car::Screen(true,U,T),Moving=Car::Pane(true,U,T,-1.,0.);
        assert(Find(0,Fixed) && Find(14,Moving));
        const double Distance=std::sqrt((Fixed-Moving).Dot(Fixed-Moving));
        assert(Distance>.25 && Distance<.82);
    };
    for (int J=0;J<=104;++J)
    {
        const double U=J/104.;
        assert(Find(0,Car::Screen(false,U,1.)));
        Hatch(U,1.);
    }
    for (int I:{0,1})
    {
        const int S=2*I-1;
        for (int J=0;J<=50;++J)
        {
            const double Z=J<=22 ? std::lerp(59.,85.,J/22.) : 85.+.25*(J-22);
            const auto Corner=Car::TailPoint(S,(Z-59.)/33.);
            const auto Wing=Car::Skin(S,-197.,Z);
            assert((Wing-Corner).Dot(Wing-Corner)<1.e-10);
            assert(Find(0,Corner));
        }
        for (int J=0;J<=64;++J)
        {
            const double T=J/64.;
            Hatch(I,T);
            const auto Q=Car::Screen(false,I,T);
            assert(Find(0,Q) && Find(10+I,Q));
            assert(Find(10+I,Car::Upper(S,Car::Divider(T)+.18,T)));
            assert(Find(12+I,Car::Upper(S,Car::Divider(T)-.18,T)));
        }
        for (int J=0;J<=38;++J)
        {
            const double Z=std::lerp(28.08,92.,J/38.);
            assert(Find(10+I,Car::Skin(S,-38.82,Z)));
            assert(Find(12+I,Car::Skin(S,-39.18,Z)));
        }
        for (int J=0;J<=52;++J)
        {
            const double T=J*Niva::Pi/52.;
            const double Z=28.08+33.5*std::sin(T);
            for (bool Back:{false,true})
            {
                const auto Hub=PosadkaLineup::Hub(I+(Back ? 2 : 0),PosadkaLineup::Lanos);
                assert(Hub.X==(Back ? -133. : 119.) && Hub.Z==28.08);
                assert(Hub.Y==S*(Back ? 71.25 : 70.25));
                const double X=Hub.X-33.5*std::cos(T);
                assert(Find(Back ? 0 : 8+I,Car::Skin(S,X,Z)));
            }
        }
    }
}

// Проверяем фактические координаты водителя и передней двери. У водителя
// должен остаться зазор до потолка, обшивки двери и внутренней стороны стекла.
void Driver(const fs::path& Root)
{
    using Car=Lanos::Shell;
    std::vector<FSection> Parts;
    const auto Bytes=Read(Root/"meshes"/"driver_torp.p35",Parts);
    const auto& Original=PosadkaFleet::Cabin(3);
    const auto Cabin=PosadkaLineup::Layout(PosadkaLineup::Lanos);
    assert(Cabin.Driver.X==Original.Driver.X && Cabin.Driver.Y==Original.Driver.Y &&
           Cabin.Driver.Z==Original.Driver.Z && Cabin.Pivot.X==Original.Pivot.X &&
           Cabin.Pivot.Y==Original.Pivot.Y && Cabin.Pivot.Z==Original.Pivot.Z);
    assert(Original.Driver.X> -38.82 && Original.Pivot.X<65.82);
    unsigned Head=0;
    for (const auto& S:Parts) for (unsigned I=0;I<S.NumVertices;++I)
    {
        const auto [X,Y,Z]=Point(S.Vertex(I));
        assert(Y<0.);
        if (Z<92.)
        {
            assert(std::abs(Y)<Car::Half(X,Z)-6.);
            continue;
        }
        const double T=std::clamp((Z-92.)/(Car::Crown(X)-92.),0.,1.);
        assert(std::abs(Y)<Car::Upper(1,X,T).Y-1.);
        if (Z>121.)
        {
            const auto R=Car::Roof((X+131.)/137.,.5+Y/121.);
            assert(Z<R.Z-4.);
            ++Head;
        }
    }
    assert(Head>0);
}

// У новых поверхностей ни одна из трёх нормалей не должна уходить
// под соседнюю грань даже на заворотах у фар и вырезах арок.
void CheckWinding()
{
    Lanos::Shell Body(-1);
    Body.Bodywork();
    assert(Body.Valid);
    for (const auto& G:Body.Out)
        for (std::size_t I=0;I<G.Indices.size();I+=3)
        {
            const auto& A=G.Vertices.at(G.Indices[I]);
            const auto& B=G.Vertices.at(G.Indices[I+1]);
            const auto& C=G.Vertices.at(G.Indices[I+2]);
            const auto N=(Point(C)-Point(A)).Cross(Point(B)-Point(A));
            assert(N.Dot(N)>1.e-13);
            for (const auto* V:{&A,&B,&C})
                assert(N.Dot({V->Normal[0],V->Normal[1],V->Normal[2]})>0.);
        }
}
}

int main(int argc,char** argv)
{
    const fs::path Root=argc>1 ? argv[1] : "unreal/Content/PosadkaData";
    Driver(Root);
    CheckWinding();
    Skins Mesh;
    const auto Full=Check(Root,-1,Mesh);
    Counts Split{};
    for (int K=0;K<15;++K)
    {
        const auto Panel=Check(Root,K,Mesh);
        for (unsigned I=0;I<Split.size();++I) Split[I]+=Panel[I];
    }
    for (unsigned M:{2,3,4,5,17,18}) assert(Full[M]==Split[M]);
    CheckMetal(Mesh);
    std::cout<<"Lanos T100: torp + 15 panels, arches, glazing, lights, seams, winding OK\n";
}
