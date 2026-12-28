// c++ -std=c++20 -Og -Wall -Wextra -Werror -pedantic Tests/RearClearance.cpp -o Saved/RearClearance
// Saved/RearClearance Content/PosadkaData > Saved/rear.csv
#include "../Source/PosadkaBake/Private/P35Lineup.h"
#include "../Source/PosadkaBake/Private/P35Arch.h"
#include "../Source/PosadkaBake/Private/P35FactoryBrake.h"
#include "../Source/PosadkaBake/Private/P35WheelCarrier.h"
#include "../Source/PosadkaBake/Private/P35TyreFlex.h"
#include "../Source/PosadkaBake/Private/P35RimBarrel.h"
#include "ReleaseMesh.h"
#include <iostream>
#include <stdexcept>

namespace
{
using namespace PosadkaBake;
using Mesh=std::vector<FRefinedSection>;
using Axles=std::array<FRefinedSection,4>;
using ReleaseMesh::PanelMesh;
namespace fs=std::filesystem;

void Check(bool OK,const char* Where)
{
    if (!OK) throw std::runtime_error(Where);
}

Mesh Build(const fs::path& File,int Id,int Base,bool Before,std::vector<FSection>& Parts,Axles& Brakes)
{
    const auto Bytes=ReleaseMesh::Read(File);
    FRefinedSection Body,Arches;
    Check(!Parse(Bytes,Parts) && FactoryBrake::Split(Base,Parts,Body,Brakes),"brakes");
    std::vector<std::vector<FVertex>> Fitted;
    Coachwork::SeatRails(Base,Parts,Fitted);
    Mesh M;
    Check(Arch::Fit(Base,Parts,Arches) && RefineBody(Parts,M,6.,Arch::Detail(Base)) &&
          Coachwork::Dress(Base,File.stem().string(),Parts,M) && Coachwork::ShapeBody(Base,M) &&
          Coachwork::Finish(Base,Parts,M),"panel");
    Coachwork::MarkGlass(Parts,M);
    // На обеих сторонах сравнения одинаковая арка. Изменяется только настил.
    if (Before)
        Check(Lineup::BeforeContour(Id,0,Parts,M) && RoofCrown::Apply(Id,0,Parts,M) &&
              FenderCrown::Apply(Id,0,Parts,M) && BodyContour::Apply(Id,0,Parts,M) &&
              WheelLiner::Fit(Id,0,Parts,M),"original");
    else Check(Lineup::Build(Id,0,Parts,M),"assembled");
    Check(Parts.size()==M.size(),"sections");
    return M;
}

// Собираем только настил: внешний обвес, арки и кузов проверяются
// независимо на побайтовую неизменность. Все размеры в сантиметрах.
PanelMesh Extract(const FRefinedSection& M,bool Floor)
{
    PanelMesh P;
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        if (Floor && !RearClearance::BootLiner(M.Vertices[M.Indices[I]])) continue;
        const unsigned Offset=unsigned(P.Rest.size());
        for (int J=0;J<3;++J)
        {
            const auto& V=M.Vertices[M.Indices[I+J]];
            Check(!Floor || RearClearance::BootLiner(V),"mixed face");
            P.Rest.push_back({V.Position[0],V.Position[1],V.Position[2]});
        }
        P.Faces.push_back({Offset,Offset+1,Offset+2});
    }
    Check(!P.Faces.empty(),"empty mesh");
    P.Split(0,unsigned(P.Faces.size()));
    P.Bounds.resize(P.Faces.size());
    P.Now.resize(P.Rest.size());
    P.Update(nullptr,{});
    return P;
}

// Нижняя граница просвета по XY для всего хода подвески, полного
// оборота и любого крена/клевка в ограничителе APosadkaCar::ChassisMount.
// Обе компоненты ограничены независимо, с запасом относительно их суммы.
double Gap(const PanelMesh& Floor,const PanelMesh& Part,PosadkaDamage::Point Hub,int Id)
{
    const PosadkaDrive::State D;
    const auto F=PosadkaDamage::StockHub(Id,1);
    const double Pitch=3./F.X,Roll=3./std::max(F.Y,std::abs(Hub.Y));
    double R=0.,W=0.;
    for (const auto& V:Part.Rest)
    {
        R=std::max(R,std::hypot(V.X,V.Z));
        W=std::max(W,std::abs(V.Y));
    }
    const double Arm=std::abs(Hub.X)+R;
    const double Height=R+100.*std::max(D.Rebound(),D.Compression())+std::abs(Hub.Z-28.08);
    const double X=R+(1.-std::cos(Pitch))*Arm+std::sin(Pitch)*Height;
    const double Y=W+(1.-std::cos(Roll))*(std::abs(Hub.Y)+W)+
                   std::sin(Roll)*(Height+std::sin(Pitch)*Arm);
    double Min=1.e6;
    for (const auto& B:Floor.Bounds)
    {
        const double DX=std::max({0.,B.Lo.X-Hub.X-X,Hub.X-B.Hi.X-X});
        const double DY=std::max({0.,B.Lo.Y-Hub.Y-Y,Hub.Y-B.Hi.Y-Y});
        Min=std::min(Min,std::hypot(DX,DY));
    }
    return Min;
}

void Test(const fs::path& Root,int Id)
{
    const int Base=PosadkaLineup::Cars[Id].Source;
    const std::string Name=PosadkaDrive::Fleet[Base].Type;
    const auto Path=Root/"panels"/(Name+"_0.p35");
    std::vector<FSection> Parts,Old;
    Axles Hubs;
    const auto Before=Build(Path,Id,Base,true,Old,Hubs);
    auto After=Build(Path,Id,Base,false,Parts,Hubs);
    Check(Before.size()==After.size(),"section count");
    const auto Once=After;
    Check(RearClearance::Fit(Id,0,Parts,After),"repeat");
    unsigned Changed=0,Faces=0;
    std::size_t Floor=Parts.size();
    for (std::size_t K=0;K<Parts.size();++K)
    {
        const auto& A=Before[K]; const auto& B=After[K];
        const auto& S=Parts[K];
        Check(S.Material==Old[K].Material && A.Indices==B.Indices && A.Vertices.size()==B.Vertices.size() &&
              S.Vertices==B.View(S.Material).Vertices && S.Indices==B.View(S.Material).Indices,"topology");
        for (std::size_t I=0;I<A.Vertices.size();++I)
        {
            const auto& V=A.Vertices[I]; const auto& W=B.Vertices[I];
            Check(!std::memcmp(&W,&Once[K].Vertices[I],sizeof(W)),"repeat changed a vertex");
            if (!std::memcmp(&V,&W,sizeof(V))) continue;
            Check((Floor==Parts.size() || Floor==K) && S.Material==1 &&
                  RearClearance::BootLiner(V) && RearClearance::BootLiner(W) &&
                  !std::memcmp(V.UV,W.UV,sizeof(V.UV)) && !std::memcmp(V.Color,W.Color,sizeof(V.Color)) &&
                  V.Position[0]==W.Position[0] && V.Position[2]==W.Position[2] &&
                  std::abs(W.Position[1])<=std::abs(V.Position[1]) &&
                  std::abs(std::hypot(W.Normal[0],W.Normal[1],W.Normal[2])-1.)<.0001,"off floor");
            Floor=K;
            ++Changed;
        }
        if (Floor!=K) continue;
        for (std::size_t I=0;I<A.Indices.size();I+=3)
        {
            const auto J=A.Indices[I],L=A.Indices[I+1],N=A.Indices[I+2];
            if (!RearClearance::BootLiner(A.Vertices[J])) continue;
            const auto Area=[&](const auto& M)
            {
                const auto P=Vintage::Point(M.Vertices[J]);
                return (Vintage::Point(M.Vertices[L])-P).Cross(Vintage::Point(M.Vertices[N])-P);
            };
            const auto P=Area(A),Q=Area(B);
            Check(P.Dot(Q)>.5*P.Dot(P),"reversed or collapsed face");
            if (A.Vertices[J].Position[1]!=B.Vertices[J].Position[1] ||
                A.Vertices[L].Position[1]!=B.Vertices[L].Position[1] ||
                A.Vertices[N].Position[1]!=B.Vertices[N].Position[1]) ++Faces;
        }
    }
    Check(Changed && Faces,"empty cutout");
    const auto Original=Extract(Before[Floor],true),Fitted=Extract(After[Floor],true);
    for (int I:{2,3})
    {
        const auto Hub=PosadkaDamage::StockHub(Id,I);
        const int Side=I==3 ? 1 : -1;
        const std::string Wheel=Name+(I==3 ? "_wheel_rr" : "_wheel_rl");
        std::vector<FSection> Sections;
        const auto Raw=ReleaseMesh::Read(Root/"meshes"/(Wheel+".p35"));
        FRefinedSection Close,Far,Metal,Carrier,Flex,Trim,S[2];
        Check(BrakeCasting::Machine(Hubs[I],Side,Close,Far) && !Parse(Raw,Sections) &&
              WheelTrim::Bake(Wheel,Sections,Trim) && TyreFlex::StockWheelSections(Sections.at(0),false,S) &&
              RimBarrel::Close(Wheel,true,S[0].View(1),Metal) &&
              WheelCarrier::Fit(Wheel,true,Metal.View(1),Carrier) &&
              TyreFlex::Build(S[1].View(1),Side,Flex),"corner");
        for (const auto* Item:{&Close,&Far,&Carrier,&Flex})
        {
            auto Part=Extract(*Item,false);
            for (auto& P:Part.Rest)
            {
                P.X*=PosadkaLineup::WheelScale(Id);
                P.Z*=PosadkaLineup::WheelScale(Id);
                P.Y*=PosadkaLineup::WheelWidthScale(Id);
            }
            const double Clear=Gap(Fitted,Part,Hub,Id);
            Check(Clear>.5,"less than five millimetres");
            const double Travel=100.*PosadkaDrive::State{}.Compression();
            for (auto& P:Part.Rest) P=P+Hub+PosadkaDamage::Point{0.,0.,Travel};
            Part.Update(nullptr,{});
            const auto OldPairs=Original.Count(Part),NewPairs=Fitted.Count(Part);
            Check(!NewPairs && ((Item!=&Close && Item!=&Far) || OldPairs),"full compression");
            std::cout<<Id<<','<<I<<','<<Changed<<','<<Faces<<','
                     <<(Item==&Close ? "near" : Item==&Far ? "far" : Item==&Carrier ? "rim" : "tyre")
                     <<','<<OldPairs<<','<<NewPairs<<','<<10.*Clear<<'\n';
        }
    }
}
}

int main(int Argc,char** Argv)
try
{
    if (Argc!=2) return 2;
    std::cout<<"id,corner,vertices_moved,faces_moved,part,bump_before,bump_after,min_mm\n";
    for (int Id:{8,19}) Test(Argv[1],Id);
    return 0;
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 1;
}
