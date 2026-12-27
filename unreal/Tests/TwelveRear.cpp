// ВАЗ-2112. Проверяем готовые детали из общего пути запекания и целый кузов.
#include "../Source/PosadkaBake/Private/P35Lineup.h"
#include "../Source/PosadkaBake/Private/P35Arch.h"
#include "../Source/PosadkaBake/Private/P35FactoryBrake.h"
#include "../Source/PosadkaBake/Private/P35Steering.h"
#include "../Source/Posadka35/PosadkaPanels.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <set>

using namespace PosadkaBake;
namespace
{
using Vintage::Point;
using Coachwork::V3;
using Position=std::array<float,3>;

Position Key(const FVertex& V)
{
    return {V.Position[0],V.Position[1],V.Position[2]};
}

double Gap(double X,double Y,double U,double V)
{
    const double L=U*U+V*V;
    const double T=L ? std::clamp(-(X*U+Y*V)/L,0.,1.) : 0.;
    return std::hypot(X+U*T,Y+V*T);
}

// На каждом узле соединения есть пара совпадающих точек двух деталей.
// Ленты касаются верхней плоскости щитка, не выступая снизу.
void Mounts(const FRefinedSection& M)
{
    int Joined[32]{};
    unsigned Straps=0;
    for (const auto& V:M.Vertices)
    {
        const auto [X,Y,Z]=Point(V);
        if (std::abs(X+176.8)<.0001 && std::abs(std::hypot(Y-35.5,Z-25.55)-2.54)<.0001)
        {
            const double A=std::atan2(Z-25.55,Y-35.5)*16./std::numbers::pi;
            assert(std::abs(A-std::round(A))<.0001);
            ++Joined[(int(std::lround(A))+32)%32];
        }
        if (X< -173. || X> -161. || std::abs(Y-35.5)>.0001 || Z>=21. ||
            !Coachwork::FrontTrim::Match(V,.53,.54)) continue;
        ++Straps;
        double Upper=0.,Lower=100.;
        for (std::size_t K=0;K<M.Indices.size();K+=3)
        {
            const auto& Start=M.Vertices[M.Indices[K]];
            if (!Coachwork::FrontTrim::Match(Start,1.,0.)) continue;
            const auto A=Point(Start);
            const auto B=Point(M.Vertices[M.Indices[K+1]])-A,C=Point(M.Vertices[M.Indices[K+2]])-A;
            const double Det=B.X*C.Y-B.Y*C.X;
            if (std::abs(Det)<1.e-8) continue;
            const double U=((X-A.X)*C.Y-(Y-A.Y)*C.X)/Det;
            const double W=((Y-A.Y)*B.X-(X-A.X)*B.Y)/Det;
            if (U<0. || W<0. || U+W>1.) continue;
            const double At=A.Z+B.Z*U+C.Z*W;
            Upper=std::max(Upper,At);
            Lower=std::min(Lower,At);
        }
        assert(Z>Lower && Z<Upper && Upper-Z<.35);
    }
    assert(Straps==4);
    for (int I:Joined) assert(I>=2);
}

// Расстояния до оси колеса и трёх изгибов трубы с учётом
// промежуточных точек рёбер, в том числе на листе за бампером.
struct Bounds
{
    double Back=0.,Width=0.,Arch=100.,Pipe=100.;
    unsigned Plate=0;
    std::set<Position> Stations;
    void Test(int Panel,unsigned Mat,const FRefinedSection& M)
    {
        for (const auto& V:M.Vertices)
        {
            const auto [X,Y,Z]=Point(V);
            if (X>=-140. || Z>56.01) continue;
            Back=std::max(Back,-X);
            Width=std::max(Width,std::abs(Y));
            if (Panel==3 || Panel==-1) Stations.insert(Key(V));
            if (Mat==18)
            {
                ++Plate;
                assert(std::abs(X+198.35)<.0001);
                assert(std::abs(Y-52.*(V.UV[0]-.5))<.0001);
                assert(std::abs(Z-38.89-11.2*(.5-V.UV[1]))<.0001);
            }
        }
        for (std::size_t K=0;K<M.Indices.size();K+=3)
        {
            const auto At=[&](int I)->const FVertex&{return M.Vertices.at(M.Indices[K+I]);};
            const auto A=Point(At(0)),B=Point(At(1)),C=Point(At(2));
            if (std::min({A.X,B.X,C.X})>=-140. || std::min({A.Z,B.Z,C.Z})>56.01) continue;
            const auto N=(C-A).Cross(B-A);
            for (int I=0;I<3;++I)
            {
                const auto& V=At(I);
                const auto& D=V.Normal;
                assert(N.Dot({D[0],D[1],D[2]})>0.);
                const auto P=Point(V),Q=Point(At((I+1)%3));
                if (Panel==3)
                    Arch=std::min(Arch,Gap(P.X+118.6,P.Z-28.08,Q.X-P.X,Q.Z-P.Z));
                if (Panel==-1 || Panel==4 || Mat==18) continue;
                if (Panel==0 && Mat==1 && !Coachwork::FrontTrim::Match(V,1.,0.)) continue;
                if (std::min(P.X,Q.X)>-176.8 || std::min(P.Z,Q.Z)>33.) continue;
                constexpr double Run[][4]={{-203.4,-192.8,21.,0.},{-192.8,-187.8,21.,.16},
                    {-187.8,-182.8,21.8,.36},{-182.8,-176.8,23.6,.325}};
                for (const auto& R:Run)
                {
                    if (std::max(P.X,Q.X)<R[0] || std::min(P.X,Q.X)>R[1]) continue;
                    const auto Height=[&](V3 L)
                    {return (L.Z-R[2]-(L.X-R[0])*R[3])/std::hypot(1.,R[3]);};
                    Pipe=std::min(Pipe,Gap(P.Y-35.5,Height(P),Q.Y-P.Y,Height(Q)-Height(P))-2.63);
                }
            }
        }
    }
};

std::vector<uint8_t> Read(const std::filesystem::path& File,std::vector<FSection>& Parts)
{
    std::ifstream In(File,std::ios::binary);
    assert(In);
    std::vector<uint8_t> Data(std::istreambuf_iterator<char>(In),{});
    assert(!Parse(Data,Parts));
    return Data;
}

void Check(const std::filesystem::path& Root,int Panel)
{
    const auto File=Panel<0 ? Root/"meshes"/"partner.p35" :
        Root/"panels"/("partner_"+std::to_string(Panel)+".p35");
    std::vector<FSection> Parts;
    const auto Data=Read(File,Parts);
    std::vector<uint8_t> Trimmed;
    if (Panel<0)
    {
        std::vector<FSection> Column;
        const auto Wheel=Read(Root/"meshes"/"saray_steering.p35",Column);
        assert(SplitSteering(4,Parts,Column,Trimmed));
    }
    FRefinedSection Body,Arches;
    std::array<FRefinedSection,4> Hubs;
    if (!Panel) assert(FactoryBrake::Split(4,Parts,Body,Hubs));
    std::vector<std::vector<FVertex>> Fitted;
    Coachwork::SeatRails(4,Parts,Fitted);
    assert(Arch::Fit(4,Parts,Arches));
    std::vector<FRefinedSection> Storage;
    assert(RefineBody(Parts,Storage,6.,Arch::Detail(4)));
    assert(Coachwork::Dress(4,File.stem().string(),Parts,Storage));
    assert(Coachwork::ShapeBody(4,Storage));
    Coachwork::MarkGlass(Parts,Storage);
    assert(Coachwork::Finish(4,Parts,Storage));
    assert(Lineup::Build(PosadkaLineup::Twelve,Panel,Parts,Storage));
    if (Panel==0 || Panel==14)
    {
        // Ось должна пройти между металлом крыши и рамкой заднего стекла.
        constexpr int Id=PosadkaLineup::Twelve;
        const int Model=PosadkaPanels::Profile(Id,PosadkaLineup::Cars[Id].Base);
        PosadkaPanels::Panel Hatch;
        Hatch.Hit(Model,12,{0.,.63,-2.035},{0,0,1},14.,.17);
        assert(Hatch.Moving);
        for (int J:{1,2})
        {
            const auto Pin=Hatch.Joint[J].At;
            const V3 Bolt{100.*Pin.Z,-100.*Pin.X,100.*Pin.Y};
            double Near=1000.;
            for (std::size_t I=0;I<Parts.size();++I)
                if (Parts[I].Material==(Panel==0 ? 21u : 1u))
                    for (const auto& V:Storage[I].Vertices)
                    {
                        const auto D=Point(V)-Bolt;
                        Near=std::min(Near,D.Dot(D));
                    }
            assert(Near<1.3*1.3);
        }
    }
    if (Panel==14 || Panel==-1)
    {
        // Все точки обеих прокладок попадают на металл под спойлером.
        const auto Get=[&](unsigned Material)->const FRefinedSection&
        {
            const auto It=std::find_if(Parts.begin(),Parts.end(),
                [&](const FSection& M){return M.Material==Material;});
            assert(It!=Parts.end());
            return Storage[It-Parts.begin()];
        };
        const auto& Skin=Get(21);
        const auto& Pane=Get(2);
        int Foot[2]{};
        for (const auto& V:Get(1).Vertices)
        {
            if (!Coachwork::FrontTrim::Match(V,.585,.01) || V.Color[0]!=2 || V.Color[1]!=3) continue;
            const auto [X,Y,Z]=Point(V);
            const double Base=Samara::Support(Skin,X,Y);
            assert(Base>95. && Base<103.);
            assert(Samara::Support(Pane,X,Y)==0.);
            assert(Z>=Base-.105);
            if (Z<Base)
            {
                assert(std::abs(Z-Base+.09)<.002);
                ++Foot[Y>0.];
            }
        }
        assert(Foot[0]==49 && Foot[1]==49);
        if (Panel==14) return;
    }

    for (int Style=0;Style<=(Panel==3 ? 2 : 0);++Style)
    {
        if (Style) assert(SamaraKits::Apply(PosadkaLineup::Twelve,Panel,Style,Parts,Storage));
        Bounds B;
        for (std::size_t I=0;I<Parts.size();++I)
        {
            const auto Mat=Parts[I].Material;
            if (Mat!=1 && Mat!=21 && Mat!=18) continue;
            assert(Parts[I].NumVertices==Storage[I].Vertices.size());
            if (Panel<=0 && Mat==1) Mounts(Storage[I]);
            B.Test(Panel,Mat,Storage[I]);
        }
        std::cout<<Panel<<'/'<<Style<<" Xmin "<<-B.Back;
        if (Panel==3) std::cout<<" arch "<<B.Arch;
        if (Panel==3 || !Panel) std::cout<<" pipe gap "<<B.Pipe;
        std::cout<<std::endl;
        if (Panel==4) assert(B.Back<195.4 && B.Back>195.);
        if (!Panel) assert(std::abs(B.Back-203.4)<.001 && B.Pipe>.25 && B.Pipe<5.);
        if (Panel!=3 && Panel!=-1) continue;
        assert(B.Plate==85 && std::abs(B.Back-203.5)<.0001 && std::abs(B.Width-84.)<.0001);
        if (Panel==3) assert(B.Arch>35. && B.Arch<36. && B.Pipe>.95 && B.Pipe<2.);
        // Проверяем каждую кромку фальца и полки в обеих сборках.
        const TenBumpers::Bumper Stock{false};
        for (int I=-TenBumpers::End;I<=TenBumpers::End;++I)
            for (int J=0;J<=TenBumpers::Bottom;++J)
            {
                if (J>5 && std::abs(I)<TenBumpers::Wall) continue;
                auto P=Key(Stock.Surface(I,J));
                if (std::abs(I)<TenBumpers::Wall)
                    P[0]=float(P[0]+9.5*Coachwork::Step(155.25,185.,-P[0]));
                assert(B.Stations.contains(P));
            }
    }
}
}
int main(int argc,char** argv)
{
    for (int Panel:{3,0,4,14,-1}) Check(argc>1 ? argv[1] : "unreal/Content/PosadkaData",Panel);
}
