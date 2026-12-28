// c++ -std=c++20 -Og -Wall -Wextra -Werror -pedantic Tests/BrakeShield.cpp -o Saved/BrakeShield
// Saved/BrakeShield Content/PosadkaData > Saved/shields.csv
#include "../Source/PosadkaBake/Private/P35Lineup.h"
#include "../Source/PosadkaBake/Private/P35Arch.h"
#include "../Source/PosadkaBake/Private/P35FactoryBrake.h"
#include "../Source/PosadkaBake/Private/P35BrakeCasting.h"
#include "../Source/PosadkaBake/Private/P35WheelCarrier.h"
#include "../Source/PosadkaBake/Private/P35TyreFlex.h"
#include "../Source/PosadkaBake/Private/P35RimBarrel.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>

namespace
{
namespace fs=std::filesystem;
using namespace PosadkaBake;
using Mesh=std::vector<FRefinedSection>;

void Check(bool OK,const char* Where)
{
    if (!OK) throw std::runtime_error(Where);
}

std::vector<std::uint8_t> Read(const fs::path& Path,std::vector<FSection>& Parts)
{
    std::ifstream In(Path,std::ios::binary);
    if (!In) throw std::runtime_error(Path.string());
    std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(In),{});
    if (const auto* Error=Parse(Bytes,Parts)) throw std::runtime_error(Error);
    return Bytes;
}

Mesh Build(const fs::path& File,int Id,int Base,bool Before,std::vector<FSection>& Parts)
{
    const auto Bytes=Read(File,Parts);
    std::vector<std::vector<FVertex>> Fitted;
    Coachwork::SeatRails(Base,Parts,Fitted);
    FRefinedSection Arches;
    Mesh M;
    Check(Arch::Fit(Base,Parts,Arches) && RefineBody(Parts,M,6.,Arch::Detail(Base)) &&
          Coachwork::Dress(Base,File.stem().string(),Parts,M) && Coachwork::ShapeBody(Base,M) &&
          Coachwork::Finish(Base,Parts,M),"panel");
    Coachwork::MarkGlass(Parts,M);
    // Коррекции крыши, крыльев, бамперов и контуров не затрагивают панель 4.
    if (Before)
        Check(Lineup::BeforeContour(Id,4,Parts,M) &&
              (!PosadkaLineup::ClassicStyle(Id) || ClassicRails::Fit(Id,4,Parts,M)),"original");
    else Check(Lineup::Build(Id,4,Parts,M),"assembled");
    Check(Parts.size()==M.size(),"sections");
    return M;
}

// Огибающая по всем фазам вращения и углам руления от -Angle до +Angle.
// Проекции линейны на каждой грани, поэтому достаточно её вершин.
// Ось Z свободна: оценка остаётся верна на любом вертикальном ходе ступицы.
struct Sweep
{
    double X=0.,Y=0.;
    void Add(const FRefinedSection& M,int Id,double Angle)
    {
        Check(!M.Indices.empty(),"empty wheel");
        for (const auto& V:M.Vertices)
        {
            const auto& P=V.Position;
            const double R=std::hypot(double(P[0]),double(P[2]))*PosadkaLineup::WheelScale(Id);
            const double W=std::abs(P[1])*PosadkaLineup::WheelWidthScale(Id);
            const double A=std::min(Angle,std::atan2(R,W));
            X=std::max(X,std::hypot(R,W));
            Y=std::max(Y,R*std::sin(A)+W*std::cos(A));
        }
    }

    double Gap(const Mesh& M,const std::vector<FSection>& Parts,PosadkaDamage::Point Hub) const
    {
        double Min=1.e6;
        for (std::size_t K=0;K<M.size();++K) if (Parts[K].Material==1)
        {
            const auto& S=M[K];
            for (std::size_t I=0;I<S.Indices.size();I+=3)
            {
                if (!BrakeShield::Sheet(S.Vertices[S.Indices[I]])) continue;
                double Front=1.e6,Back=1.e6,Side=1.e6;
                for (int J=0;J<3;++J)
                {
                    const auto& P=S.Vertices[S.Indices[I+J]].Position;
                    Front=std::min(Front,P[0]-Hub.X-X);
                    Back=std::min(Back,Hub.X-P[0]-X);
                    Side=std::min(Side,std::abs(Hub.Y)-(Hub.Y<0 ? -P[1] : P[1])-Y);
                }
                Min=std::min(Min,std::hypot(std::max({0.,Front,Back}),std::max(0.,Side)));
            }
        }
        Check(Min<1.e6,"missing shield");
        return Min;
    }
};

void Test(const fs::path& Root,int Id)
{
    const auto& Model=PosadkaLineup::Cars[Id];
    const int Base=Model.Source;
    const std::string Name=PosadkaDrive::Fleet[Base].Type;
    const auto Path=Root/"panels"/(Name+"_4.p35");
    std::vector<FSection> Parts,Old,Shell;
    const auto Before=Build(Path,Id,Base,true,Old);
    auto After=Build(Path,Id,Base,false,Parts);
    Check(Before.size()==After.size(),"section count");
    const auto Once=After;
    Check(BrakeShield::Fit(Id,4,Parts,After),"repeat");
    unsigned Changed=0,Faces=0;
    for (std::size_t K=0;K<Parts.size();++K)
    {
        const auto& A=Before[K]; const auto& B=After[K];
        const auto& S=Parts[K];
        Check(S.Material==Old[K].Material && A.Indices==B.Indices && A.Vertices.size()==B.Vertices.size() &&
              S.Vertices==B.View(S.Material).Vertices && S.Indices==B.View(S.Material).Indices,"topology");
        for (std::size_t I=0;I<A.Vertices.size();++I)
        {
            const auto& V=A.Vertices[I]; const auto& W=B.Vertices[I];
            Check(!std::memcmp(&W,&Once[K].Vertices[I],sizeof(W)),"repeated deformation");
            if (!std::memcmp(&V,&W,sizeof(V))) continue;
            Check(S.Material==1 && BrakeShield::Sheet(V) && BrakeShield::Sheet(W) &&
                !std::memcmp(V.UV,W.UV,sizeof(V.UV)) && !std::memcmp(V.Color,W.Color,sizeof(V.Color)) &&
                V.Position[0]==W.Position[0] && V.Position[2]==W.Position[2] &&
                std::abs(W.Position[1])<=std::abs(V.Position[1]) &&
                std::abs(std::hypot(W.Normal[0],W.Normal[1],W.Normal[2])-1.)<.0001,"outside sheet");
            ++Changed;
        }
        for (std::size_t I=0;I<A.Indices.size();I+=3)
        {
            const auto J=A.Indices[I],L=A.Indices[I+1],N=A.Indices[I+2];
            if (S.Material!=1 || !BrakeShield::Sheet(A.Vertices[J])) continue;
            const auto Area=[&](const auto& M)
            {
                const auto P=Vintage::Point(M.Vertices[J]);
                return (Vintage::Point(M.Vertices[L])-P).Cross(Vintage::Point(M.Vertices[N])-P);
            };
            const auto P=Area(A),Q=Area(B);
            Check(P.Dot(Q)>0.1*P.Dot(P),"reversed or collapsed face");
            ++Faces;
        }
    }
    Check(Changed && Faces,"empty cutout");
    const auto Bytes=Read(Root/"panels"/(Name+"_0.p35"),Shell);
    std::array<FRefinedSection,4> Hubs;
    FRefinedSection Body;
    Check(FactoryBrake::Split(Base,Shell,Body,Hubs),"split");
    for (int I:{0,1})
    {
        const auto Hub=PosadkaDamage::StockHub(Id,I);
        PosadkaDrive::State Drive;
        Drive.Spec=Model.Spec;
        Drive.Steer=.74; // предел в State::Step до поправки Аккермана
        const double Angle=Drive.WheelAngle(std::abs(Hub.Y)*.01);
        const std::string Wheel=Name+(I ? "_wheel_fr" : "_wheel_fl");
        std::vector<FSection> Sections;
        const auto Raw=Read(Root/"meshes"/(Wheel+".p35"),Sections);
        FRefinedSection Close,Far,Metal,Carrier,Flex,Trim,S[2];
        const int Side=I ? 1 : -1;
        Check(BrakeCasting::Machine(Hubs[I],Side,Close,Far) && WheelTrim::Bake(Wheel,Sections,Trim) &&
              TyreFlex::StockWheelSections(Sections.at(0),Base==1,S) &&
              RimBarrel::Close(Wheel,true,S[0].View(1),Metal) &&
              WheelCarrier::Fit(Wheel,true,Metal.View(1),Carrier) &&
              TyreFlex::Build(S[1].View(1),Side,Flex),"corner");
        std::cout<<Id<<','<<I<<','<<Changed<<','<<Faces<<','<<Angle*180./std::numbers::pi;
        for (const auto* Item:{&Hubs[I],&Close,&Far,&Carrier,&Flex})
        {
            Sweep Envelope;
            Envelope.Add(*Item,Id,Angle);
            const double Gap=Envelope.Gap(After,Parts,Hub);
            Check(Envelope.Gap(Before,Old,Hub)==0.,"unexpected initial clearance");
            std::cout<<','<<Gap*10.;
            Check(Gap>.1,"less than 1 mm");
        }
        std::cout<<'\n';
    }
}
}

int main(int Argc,char** Argv)
try
{
    if (Argc!=2) return 2;
    std::cout<<"id,corner,vertices_moved,sheet_faces,steer_deg,stock_mm,near_mm,far_mm,rim_mm,tyre_mm\n";
    for (int Id:{1,6,8,10,11,19,21}) Test(Argv[1],Id);
    return 0;
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 1;
}
