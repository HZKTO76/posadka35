// c++ -std=c++20 -O2 Tests/HoodFleetRepeat.cpp -o HoodFleetRepeat
// ./HoodFleetRepeat Content/PosadkaData/runtime BAKED [--baseline] [--export DIR] [--clocks FILE]
// BAKED contains 0..23 from Coachwork. Compare the second load on the frame
// alone with the same load passed to the panel rack. Lengths in m unless noted.
#include "ImpactMesh.h"
#include "../Source/Posadka35/PosadkaPanelClock.h"
#include <cmath>
#include <iomanip>
#include <memory>
#include <numbers>
#include <string_view>

namespace
{
using namespace DebrisFixture;

void Require(bool Condition,const char* Reason)
{
    if (!Condition) throw std::runtime_error(Reason);
}

struct Road final : Scene
{
    Cloud Samples;
    Cloud Skin(int I) const override { return I==0 ? Samples:Cloud{}; }
    bool Trace(Vec,Vec,Plane&) const override {return false;}
};

void Step(Bodies& Car,const Road& World)
{
    Car.Shell().Step(PosadkaDrive::StepTime);
    Car.Panels().Step(PosadkaDrive::StepTime,Car.Shell(),{},&World);
}

double Pitch(Bodies& Car)
{
    const auto V=Car.Panels().Get(0,{}).Forward;
    const double Deg=std::atan2(V.Y,V.Z)*180./std::numbers::pi;
    Require(std::isfinite(Deg),"invalid hinge rotation");
    return Deg;
}

struct Sheet
{
    double Bottom=100.,Distance=100.,Corner=100.;
    Vec Nearest{};
    Sheet(Bodies& Body,const Cloud& Vertices,Vec At,Vec N)
    {
        auto& Rack=Body.Panels();
        const auto R=Rack.Get(0,{});
        Field Live;
        Require(R.Mode==1 && Rack.Broken(0)==1 && Rack.RaisedHood(),"expected a raised hood on two hinges");
        Require(Rack.BuildLive(0,Body.Grid,Live),"missing hood field");
        // Linear extrema on P35M vertices bound every triangle independently
        // of the sample cloud used by BelowHood.
        for (const auto& V:Vertices)
        {
            const auto D=Live.At({100.*V.Z,-100.*V.X,100.*V.Y});
            const Vec P=R.Origin+R.Apply(V+Vec{-D.Y,D.Z,D.X}*.01);
            Require(std::isfinite(P.Squared()),"nonfinite hood");
            Bottom=std::min(Bottom,P.Y);
            const double Gap=(P-At).Dot(N);
            Corner=std::min(Corner,Gap+P.Y);
            if (Gap<Distance) {Distance=Gap;Nearest=P;}
        }
    }
};

struct Trial
{
    const char* Name;
    double Low,High;
    bool Face,Deep=false;
};
constexpr Trial Cases[]={
    {"low",.26,.44,true},{"guard",.26,.82,true},{"medium",.26,.94,true},{"tall",.26,1.18,true},
    {"deep",.10,1.90,true,true},{"high",.50,1.50,false},{"wall",1.,1.,false}
};

// Optional full assembly for the VAZ-2111 guard case, one camera for both builds.
void Export(Bodies& Body,const fs::path& Src,const fs::path& Root,const std::string& Name,int Tick)
{
    const auto Dest=Root/std::to_string(Tick);
    fs::create_directories(Dest);
    Require(Body.Refresh(),"invalid export field");
    std::ofstream Log(Dest/"parts.csv");
    auto* Previous=std::cout.rdbuf(Log.rdbuf());
    try {ImpactMesh::Export(Body.Panels(),Body.Grid,Name,Src,Dest,{});}
    catch (...) {std::cout.rdbuf(Previous);throw;}
    std::cout.rdbuf(Previous);
    Require(bool(Log.flush()),"parts output");
    std::ofstream Hubs(Dest/"hubs.csv");
    Hubs<<std::setprecision(17)<<"corner,x,y,z,dx,dy,dz,toe\n";
    for (int I=0;I<4;++I)
    {
        const auto H=PosadkaDamage::StockHub(7,I);
        const auto D=Body.AtStrut(I,PosadkaDamage::StrutSite(I,H));
        Hubs<<I<<','<<H.X+D.Shift.X<<','<<H.Y+D.Shift.Y<<','<<H.Z<<','
            <<D.Shift.X<<','<<D.Shift.Y<<','<<D.Shift.Z<<','<<D.Toe<<'\n';
    }
    Require(bool(Hubs.flush()),"hubs output");
}

// The clock check uses the same guard but sends engine-sized float frames
// through the fixed-step accumulator. Compare the six common samples from
// 200 through 366.7 ms, including both detachment and the attached case.
void CheckClocks(std::ostream& Csv,int Id,int Model,const Bodies& Fresh,const Road& World,
                 Vec Corner,Vec Inward,int Side)
{
    struct Mark {int Mode,Mask;double Angle;Vec Origin;};
    Mark Reference[6]{};
    for (int Hz:{120,60,30})
    {
        auto Body=std::make_unique<Bodies>(Fresh);
        auto& Rack=Body->Panels();
        Require(Body->Shell().Hit(Corner,Inward,13.,.19,6.*Side),"clock first contact");
        Rack.Hit(Model,Corner,Inward,13.,.19,6.*Side);
        double Remainder=0.;
        for (int FrameId=0;FrameId<11*(Hz/30);++FrameId)
        {
            if (FrameId==Hz/5)
            {
                const Vec At{-Corner.X,.54,Corner.Z},N{-Inward.X,0.,Inward.Z};
                Require(Body->Refresh() && Rack.RaisedHood(),"clock missing raised hood");
                Require(Body->Shell().Hit(At,N,13.,.18,0.,.28),"clock second contact");
                HoodFace Face{};
                Face.At=At;
                Face.Normal=N;
                Face.Covered=[&](Vec P,double Depth)
                {
                    return P.Y>=.26 && P.Y<=.82 && Depth>=-.001 &&
                        std::abs((P-At).Dot({N.Z,0.,-N.X}))<=.18;
                };
                Rack.Hit(Model,At,N,13.,.18,0.,.28,&Body->Grid,&Face);
            }
            Advance(Remainder,1.f/Hz,Body->Shell(),Rack,{},{},World);
            if ((FrameId+1)%(Hz/30) || FrameId+1<Hz/5) continue;
            const int K=(FrameId+1-Hz/5)/(Hz/30);
            const auto Pose=Rack.Get(0,{});
            const Mark M{Pose.Mode,Rack.Broken(0),Pitch(*Body),Pose.Origin};
            if (Hz==120) Reference[K]=M;
            const auto& Ref=Reference[K];
            const double Diff=1000.*Norm(M.Origin-Ref.Origin);
            Require(M.Mode==Ref.Mode && M.Mask==Ref.Mask && std::abs(M.Angle-Ref.Angle)<.0001 && Diff<.01,
                    "frame-rate drift");
            Csv<<Id<<','<<Side<<','<<Hz<<','<<24+4*K<<','<<M.Mode<<','<<M.Mask<<','<<M.Angle<<','<<Diff<<'\n';
        }
    }
}

int Test(int Id,int Side,const fs::path& Runtime,const fs::path& Baked,const fs::path& Out,std::ostream* Clocks)
{
    const auto& E=PosadkaLineup::Cars[Id];
    const int Model=Profile(Id,E.Base);
    const std::string Source=Bodies::File(E.Source),Base=Bodies::File(E.Base);
    const auto Src=Baked/std::to_string(Id);
    const auto MeshPoints=Mesh(Src/(Source+"_1.p35"));
    Road World;
    World.Samples=SampleSkin(MeshPoints);
    auto First=std::make_unique<Bodies>();
    Require(First->Load(E.Base,Read(Runtime/(Base+".soft"))) && First->Select(E.Base,Id),"body");
    const double Z=Shapes[Model].FrontBumper-.05,X=.59*Side;
    const Vec Corner{X,.45,Z},Inward{-.6*Side,0.,-.8};
    if (Clocks && PosadkaLineup::TenFamily(Id)) CheckClocks(*Clocks,Id,Model,*First,World,Corner,Inward,Side);
    Require(First->Shell().Hit(Corner,Inward,13.,.19,6.*Side),"initial contact");
    First->Panels().Hit(Model,Corner,Inward,13.,.19,6.*Side);
    for (int I=0;I<24;++I) Step(*First,World);
    Require(First->Refresh(),"missing body field");
    const Vec Other{-X,0.,Z},N{.6*Side,0.,-.8};
    const Sheet Before(*First,MeshPoints,Other,N);
    const bool Save=Id==7 && Side==1 && !Out.empty();
    if (Save) Export(*First,Src,Out,Source,24);
    int Failures=0;
    for (const auto& C:Cases)
    {
        const double Half=(C.High-C.Low)*.5;
        // Positive control moves the plane 32 mm into the nearest vertex.
        Vec At=C.Deep ? Before.Nearest+N*.032:Other;
        At.Y=(C.Low+C.High)*.5;
        const double Gap=(Before.Nearest-At).Dot(N);
        const double Vertical=Before.Bottom-C.High;
        int Queries=0;
        HoodFace Face{};
        Face.At=At;
        Face.Normal=N;
        Face.Covered=[&](Vec P,double Depth)
        {
            ++Queries;
            return P.Y>=C.Low && P.Y<=C.High && Depth>=-.001 &&
                std::abs((P-At).Dot({N.Z,0.,-N.X}))<=.18;
        };
        auto Actual=std::make_unique<Bodies>(*First),Indirect=std::make_unique<Bodies>(*First);
        for (auto* Car:{Actual.get(),Indirect.get()})
            Require(Car->Shell().Hit(At,N,13.,.18,0.,Half),"second contact");
        Actual->Panels().Hit(Model,At,N,13.,.18,0.,Half,&Actual->Grid,C.Face ? &Face:nullptr);
        int Changed=0;
        double Early=0.;
        for (int Tick=1;Tick<=18;++Tick)
        {
            Step(*Actual,World);
            Step(*Indirect,World);
            const double Delta=Pitch(*Actual)-Pitch(*Indirect);
            if (Tick==3) Early=Delta;
            if (std::abs(Delta)>.0001 || Actual->Panels().Broken(0)!=Indirect->Panels().Broken(0) ||
                Actual->Panels().Get(0,{}).Mode!=Indirect->Panels().Get(0,{}).Mode) ++Changed;
            if (Save && std::string_view(C.Name)=="guard" && (Tick==3 || Tick==12 || Tick==18))
                Export(*Actual,Src,Out,Source,Tick+24);
        }
        // Unknown faces retain the original conservative contact. Make no
        // assertion about near misses inside the skin and trace allowances.
        // Use a common separating plane for all triangles, not a choice
        // of different axes per vertex. Corner stores the minimum of the
        // sum of gaps before normalization. Shift that plane in the deep run.
        const double Diagonal=Before.Corner-(At-Other).Dot(N)-C.High;
        const bool Clear=C.Face && (Gap>.08 || Vertical>.05 || (Gap>.05 && Diagonal>.13));
        const bool ExpectHit=!C.Face || C.Deep;
        const bool Wrong=Clear ? Changed>0 : ExpectHit && std::abs(Early)<1.;
        Failures+=Wrong;
        std::cout<<Id<<','<<Side<<','<<C.Name<<','<<Model<<','<<Z<<','<<Before.Bottom*1000.<<','
            <<Gap*1000.<<','<<Vertical*1000.<<','<<Queries<<','<<Early<<','
            <<Pitch(*Actual)-Pitch(*Indirect)<<','<<Actual->Panels().Broken(0)<<','
            <<Indirect->Panels().Broken(0)<<','<<Actual->Panels().Get(0,{}).Mode<<','
            <<Indirect->Panels().Get(0,{}).Mode<<','<<Changed<<','<<(Clear ? "miss":ExpectHit ? "hit":"near")
            <<','<<Wrong<<','<<Diagonal*1000.<<'\n';
    }
    return Failures;
}
}

int main(int argc,char** argv)
try
{
    if (argc<3) return 2;
    fs::path Out,File;
    bool Baseline=false;
    for (int I=3;I<argc;++I)
    {
        const std::string_view Option=argv[I];
        if (Option=="--baseline") Baseline=true;
        else if (Option=="--export" && I+1<argc) Out=argv[++I];
        else if (Option=="--clocks" && I+1<argc) File=argv[++I];
        else return 2;
    }
    std::ofstream Clocks;
    if (!File.empty())
    {
        Clocks.exceptions(std::ios::failbit|std::ios::badbit);
        Clocks.open(File);
        Clocks<<std::setprecision(10)<<"id,side,hz,tick,mode,mask,pitch_deg,origin_delta_mm\n";
    }
    int Failures=0;
    std::cout<<std::setprecision(10)
             <<"id,side,case,profile,front_m,bottom_mm,plane_gap_mm,vertical_gap_mm,queries,"
               "delta_3_deg,delta_18_deg,mask,control_mask,mode,control_mode,changed_steps,expect,failed,diagonal_sum_mm\n";
    for (int Id=0;Id<PosadkaLineup::Count;++Id) for (int Side:{1,-1})
        Failures+=Test(Id,Side,argv[1],argv[2],Out,File.empty() ? nullptr:&Clocks);
    if (Clocks.is_open()) Clocks.close();
    Require(bool(std::cout.flush()),"incomplete telemetry");
    std::cerr<<Failures<<" unexpected responses to the second strike\n";
    return !Baseline && Failures ? 1:0;
}
catch (const std::exception& Error)
{
    std::cerr<<Error.what()<<'\n';
    return 1;
}
