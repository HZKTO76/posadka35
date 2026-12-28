// c++ -std=c++20 -Og -Wall -Wextra -Werror -pedantic Tests/WheelLiner.cpp -o Saved/WheelLiner
// Saved/WheelLiner Content/PosadkaData > Saved/liner.csv
#include "../Source/PosadkaBake/Private/P35Lineup.h"
#include "../Source/PosadkaBake/Private/P35Arch.h"
#include "../Source/PosadkaBake/Private/P35FactoryBrake.h"
#include "../Source/PosadkaBake/Private/P35TyreFlex.h"
#include "ReleaseMesh.h"
#include "BeadRig.h"

namespace
{
using namespace PosadkaBake;
using PosadkaDamage::Point;
using BeadTest::Check;
using ReleaseMesh::PanelMesh;
namespace fs=std::filesystem;
using Mesh=std::vector<FRefinedSection>;

Mesh Panel(const fs::path& File,int Id,int Base,bool Before,std::vector<FSection>& Parts)
{
    const auto Bytes=ReleaseMesh::Read(File);
    FRefinedSection Body,Arches;
    std::array<FRefinedSection,4> Brakes;
    Check(!Parse(Bytes,Parts) && FactoryBrake::Split(Base,Parts,Body,Brakes),"split");
    std::vector<std::vector<FVertex>> Fitted;
    Coachwork::SeatRails(Base,Parts,Fitted);
    Mesh M;
    Check(Arch::Fit(Base,Parts,Arches) && RefineBody(Parts,M,6.,Arch::Detail(Base)) &&
          Coachwork::Dress(Base,File.stem().string(),Parts,M) && Coachwork::ShapeBody(Base,M) &&
          Coachwork::Finish(Base,Parts,M),"panel");
    Coachwork::MarkGlass(Parts,M);
    if (Before)
        Check(Lineup::BeforeContour(Id,0,Parts,M) && RoofCrown::Apply(Id,0,Parts,M) &&
              FenderCrown::Apply(Id,0,Parts,M) && BodyContour::Apply(Id,0,Parts,M) &&
              RearClearance::Fit(Id,0,Parts,M),"original");
    else Check(Lineup::Build(Id,0,Parts,M),"assembled");
    Check(Parts.size()==M.size(),"sections");
    return M;
}

void Finish(PanelMesh& P)
{
    Check(!P.Faces.empty(),"missing surface");
    P.Split(0,unsigned(P.Faces.size()));
    P.Bounds.resize(P.Faces.size());
    P.Now.resize(P.Rest.size());
    P.Update(nullptr,{});
}

void Append(PanelMesh& P,const FRefinedSection& M,std::size_t I)
{
    const auto Offset=unsigned(P.Rest.size());
    for (int J=0;J<3;++J)
    {
        const auto& V=M.Vertices[M.Indices[I+J]];
        P.Rest.push_back({V.Position[0],V.Position[1],V.Position[2]});
    }
    P.Faces.push_back({Offset,Offset+1,Offset+2});
}

struct Well
{
    PanelMesh Old[3],Now[3];

    void Load(const fs::path& File,int Id,int Base)
    {
        std::vector<FSection> Parts,Source;
        const auto Before=Panel(File,Id,Base,true,Source);
        auto After=Panel(File,Id,Base,false,Parts);
        const auto Once=After;
        Check(After.size()==Before.size() && WheelLiner::Fit(Id,0,Parts,After),"second fit");
        unsigned Changed=0;
        for (std::size_t K=0;K<Parts.size();++K)
        {
            const auto& S=Parts[K];
            const auto& A=Before[K]; const auto& B=After[K];
            Check(S.Material==Source[K].Material && A.Indices==B.Indices && A.Vertices.size()==B.Vertices.size() &&
                  S.Vertices==B.View(S.Material).Vertices && S.Indices==B.View(S.Material).Indices,"topology");
            for (std::size_t I=0;I<A.Vertices.size();++I)
            {
                const auto& V=A.Vertices[I]; const auto& W=B.Vertices[I];
                Check(!std::memcmp(&W,&Once[K].Vertices[I],sizeof(W)),"second deformation");
                if (!std::memcmp(&V,&W,sizeof(V))) continue;
                Check(S.Material==1 && WheelLiner::Classify(V)!=WheelLiner::Piece::Other &&
                    !std::memcmp(V.UV,W.UV,sizeof(V.UV)) && !std::memcmp(V.Color,W.Color,sizeof(V.Color)) &&
                    V.Position[0]==W.Position[0] && std::abs(std::hypot(W.Normal[0],W.Normal[1],W.Normal[2])-1.)<.0001,
                    "trim or material");
                ++Changed;
            }
            if (S.Material!=1) continue;
            for (std::size_t I=0;I<A.Indices.size();I+=3)
            {
                const auto J=A.Indices[I],L=A.Indices[I+1],N=A.Indices[I+2];
                const int Part=int(WheelLiner::Classify(A.Vertices[J]))-1;
                if (Part<0) continue;
                const auto Area=[&](const auto& M)
                {
                    const auto P=Vintage::Point(M.Vertices[J]);
                    return (Vintage::Point(M.Vertices[L])-P).Cross(Vintage::Point(M.Vertices[N])-P);
                };
                const auto P=Area(A),Q=Area(B);
                Check(P.Dot(Q)>.1*P.Dot(P),"fold");
                Append(Old[Part],A,I);
                Append(Now[Part],B,I);
            }
        }
        Check(Changed>0,"missing correction");
        for (auto& P:Old) Finish(P);
        for (auto& P:Now) Finish(P);
    }
};

// Два луча одной стороны проходят через плавную волну длиной 1,75 м.
// Скорость вдоль дорожки задаёт фазу. Руль нагружает подвеску поперечно.
// Стенд без препятствий, проколов, тюнинга и смятия несущего кузова.
struct Pose
{
    double Travel=0.,Pitch=0.,Roll=0.,Spin=0.;
    Point Apply(Point Hub,Point P) const
    {
        const double CS=std::cos(Spin),SS=std::sin(Spin),CP=std::cos(Pitch),SP=std::sin(Pitch);
        const double X=Hub.X+CS*P.X+SS*P.Z,Y=Hub.Y+P.Y,Z=Hub.Z-28.08+Travel+CS*P.Z-SS*P.X;
        const double T=CP*Z-SP*X;
        return {CP*X+SP*Z,std::cos(Roll)*Y-std::sin(Roll)*T,28.08+std::sin(Roll)*Y+std::cos(Roll)*T};
    }
};

Pose Peak(int Id,int I,int Kmh,double Height,int Turn)
{
    using PosadkaDrive::StepTime;
    BeadTest::Rig A(Id,I==3 ? 1 : -1,0,BeadTest::Impact::Stock);
    auto& D=A.D;
    D.Vx=Kmh/3.6;
    double Phase=-4.,High=-100.;
    Pose Result;
    for (int Tick=0;Tick<180;++Tick)
    {
        PosadkaDrive::Contact P[4];
        bool Touch[4]{};
        double Grade[4]{};
        const double Up=std::cos(D.Pitch)*std::cos(D.Roll);
        for (int K=0;K<4;++K)
        {
            const auto Q=A.Offset(K);
            const double T=std::clamp((Phase+Q.X)/1.75,0.,1.);
            const double H=K%2==I%2 ? Height : 0.;
            P[K]={Q.X,Q.Y,H*.5*(1.-std::cos(2.*std::numbers::pi*T)),true,Q.Z};
            Grade[K]=H*std::numbers::pi/1.75*std::sin(2.*std::numbers::pi*T)*D.Forward();
        }
        PosadkaDrive::Road Road(P,D.Pitch,D.Roll);
        D.Support(Road,P,Up,A.Z);
        for (int K=0;K<4;++K)
        {
            Touch[K]=P[K].Height-P[K].MountHeight>=std::max(A.Z,Road.Height)-D.Rebound()*Up;
            A.Arch.RoadHit(D,K,P[K].Height,Touch[K],A.Spin[K],Grade[K]);
        }
        PosadkaDrive::Controls Keys;
        Keys.Steering=.4*Turn;
        D.Advance(Keys,Road,A.Z);
        A.Arch.Step(D,P,Touch,A.Travel,A.Spin,false);
        const double Vertical=std::cos(D.Pitch)*std::cos(D.Roll);
        for (int K=0;K<4;++K)
        {
            const auto& W=A.Arch.Wheel[K];
            Check(!W.Pinch && !W.Force && !D.Tyres.Mask,"spurious wheel damage");
            A.Spin[K]=std::remainder(A.Spin[K]+W.Roll*D.HubSpeed(P[K],W.Side,0.)*StepTime,2.*std::numbers::pi);
            A.Travel[K]=D.RestStroke(100.*(P[K].Height-A.Z-A.Offset(K).Z)/Vertical,0.,true);
        }
        A.Z+=D.ResolveStrokes(A.Travel)*Vertical*.01;
        Phase+=D.Forward()*StepTime;
        const double Stroke=std::abs(A.H[0].X*D.BodyPitch)+std::max(A.H[1].Y,A.H[3].Y)*std::abs(D.BodyRoll);
        const double Limit=1./std::hypot(1.,Stroke/.03);
        const Pose Sample{A.Travel[I],D.BodyPitch*Limit,D.BodyRoll*Limit,A.Spin[I]};
        const auto Z=Sample.Apply(A.H[I]*100.,{}).Z;
        if (Z>High) { High=Z; Result=Sample; }
    }
    return Result;
}

void Test(const fs::path& Root,int Id)
{
    const int Base=PosadkaLineup::Cars[Id].Source;
    const std::string Name=PosadkaDrive::Fleet[Base].Type;
    Well Panels;
    Panels.Load(Root/"panels"/(Name+"_0.p35"),Id,Base);
    for (int I:{2,3})
    {
        const auto Hub=PosadkaDamage::StockHub(Id,I);
        const std::string Wheel=Name+(I==3 ? "_wheel_rr" : "_wheel_rl");
        const auto Raw=ReleaseMesh::Read(Root/"meshes"/(Wheel+".p35"));
        std::vector<FSection> Sections;
        FRefinedSection Trim,Flex,S[2];
        Check(!Parse(Raw,Sections) && WheelTrim::Bake(Wheel,Sections,Trim) &&
              TyreFlex::StockWheelSections(Sections.at(0),false,S) &&
              TyreFlex::Build(S[1].View(1),I==3 ? 1 : -1,Flex),"tyre");
        PanelMesh Tyre;
        for (std::size_t J=0;J<Flex.Indices.size();J+=3) Append(Tyre,Flex,J);
        Finish(Tyre);
        const auto Rest=Tyre.Rest;
        unsigned Original[3]{};
        auto CheckPose=[&](Pose At,int Speed,int Height,int Turn)
        {
            for (std::size_t K=0;K<Rest.size();++K) Tyre.Rest[K]=At.Apply(Hub,Rest[K]);
            Tyre.Update(nullptr,{});
            std::cout<<Id<<','<<I<<','<<Speed<<','<<Height<<','<<Turn<<','<<At.Travel<<','<<At.Apply(Hub,{}).Z-Hub.Z;
            for (int J=0;J<3;++J)
            {
                const auto Old=Tyre.Count(Panels.Old[J]),Now=Tyre.Count(Panels.Now[J]);
                Original[J]+=Old;
                std::cout<<','<<Old<<','<<Now;
                Check(!Now,"unexpected contact");
            }
            std::cout<<'\n';
        };
        CheckPose({},0,0,0);
        CheckPose({8.5},0,0,0);
        for (int Speed:{30,55}) for (int Height:{0,4,8,12,16}) for (int Turn:{-1,0,1})
            CheckPose(Peak(Id,I,Speed,.01*Height,Turn),Speed,Height,Turn);
        Check(Original[0] && Original[1] && Original[2],"missing baseline");
    }
}
}

int main(int Argc,char** Argv)
try
{
    if (Argc!=2) return 2;
    std::cout<<"id,corner,kmh,bump_cm,turn,travel_cm,rise_cm,arch_old,arch_new,side_old,side_new,bulk_old,bulk_new\n";
    for (int Id:{8,19}) Test(Argv[1],Id);
    return 0;
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 1;
}
