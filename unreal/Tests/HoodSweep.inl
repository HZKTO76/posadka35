// python3 -B Tests/PillarSweep.py --hood Saved/Coachwork/3
// Настоящие MoveSwept и Crash с заданным первым касанием бокса и лучами
// против ступенчатой грани. Размеры World в см, вершины и нагрузки в м.
#include "ImpactMesh.h"
#include <iomanip>
#include <numbers>
#include <string_view>

namespace HoodSweep
{
namespace fs=std::filesystem;
using DebrisFixture::Cloud;
using PosadkaSoft::Vec;
using PosadkaDamage::Bodies;

struct Surface final : PosadkaPanels::Scene
{
    Cloud Samples;
    Cloud Skin(int I) const override { return I==0 ? Samples:Cloud{}; }
    bool Trace(Vec,Vec,PosadkaPanels::Plane&) const override { return false; }
};

void Step(Bodies& Car,const Surface& Road)
{
    Car.Shell().Step(PosadkaDrive::StepTime);
    Car.Panels().Step(PosadkaDrive::StepTime,Car.Shell(),{},&Road);
}

void Export(Bodies& Car,const fs::path& Src,const fs::path& Out)
{
    fs::create_directories(Out);
    if (!Car.Refresh()) throw std::runtime_error("field");
    auto* Previous=std::cout.rdbuf(std::cerr.rdbuf());
    ImpactMesh::Export(Car.Panels(),Car.Grid,"torp",Src,Out,{});
    std::cout.rdbuf(Previous);
    std::ofstream Hubs(Out/"hubs.csv");
    Hubs<<std::setprecision(17)<<"corner,x,y,z,dx,dy,dz,toe\n";
    for (int I=0;I<4;++I)
    {
        const auto H=PosadkaDamage::StockHub(3,I);
        const auto D=Car.AtStrut(I,PosadkaDamage::StrutSite(I,H));
        Hubs<<I<<','<<H.X+D.Shift.X<<','<<H.Y+D.Shift.Y<<','<<H.Z<<','
            <<D.Shift.X<<','<<D.Shift.Y<<','<<D.Shift.Z<<','<<D.Toe<<'\n';
    }
    if (!Hubs.flush()) throw std::runtime_error("hubs");
}

double Pitch(Bodies& Car)
{
    const auto V=Car.Panels().Get(0,{}).Forward;
    return std::atan2(V.Y,V.Z)*180./std::numbers::pi;
}

struct Record
{
    double Angle=0.;
    int Mask=0;
    unsigned Tyres=0;
    std::array<double,4> Air{};
    Cloud Frame;
};

Record Run(const Surface& Road,const Cloud& Vertices,const fs::path& Src,const fs::path& Out,
           int Side,int Tilt,std::string_view Case)
{
    auto Ptr=std::make_unique<APosadkaCar>();
    auto& Car=*Ptr;
    Setup(Car,3,0);
    BeadTest::Rig Stock(3,Side,false,BeadTest::Impact::Stock);
    auto& Drive=Car.Drive;
    Drive=Stock.D;
    Car.Arches=Stock.Arch;
    auto& Body=Car.Bodies;
    const auto Bytes=DebrisFixture::Read("Content/PosadkaData/runtime/torp.soft");
    if (!Body.Load(3,Bytes) || !Body.Select(3,3)) throw std::runtime_error("body");
    const Vec Corner{.59*Side,.45,2.02},Inward{-.6*Side,0.,-.8};
    if (!Body.Shell().Hit(Corner,Inward,13.,.19,6.*Side)) throw std::runtime_error("first hit");
    Body.Panels().Hit(3,Corner,Inward,13.,.19,6.*Side);
    for (int I=0;I<24;++I) Step(Body,Road);
    if (!Body.Refresh() || Body.Panels().Broken(0)!=1) throw std::runtime_error("latch");
    const bool Save=Side==1 && Tilt==0 && Case=="post" && !Out.empty();
    if (Save) Export(Body,Src,Out/"24");

    auto& Map=Car.Map;
    Map.Local=true;
    Map.HalfSpan=55.;
    Map.Low=26.;
    Map.High=Case=="high" ? 152.:44.;
    Map.Origin=28.;
    Map.Separate=Case=="nearby";
    Map.Recess=Case=="behind" ? 4.:0.;
    Map.Post=Case=="low" || Case=="high" ? 0. : (Case=="opposite" ? 22.:-22.)*Side;
    if (Case=="short") Map.PostTop=110.;
    Drive.Yaw=.63;
    Drive.Pitch=.06*Tilt;
    Drive.Roll=.08*Tilt;
    Car.Body->pose.rotation=FQuat(FVector::ForwardVector,.025*Tilt);
    const auto Basis=Car.RoadRotation().Quaternion()*Car.Body->pose.rotation;
    Map.Up=Basis.GetUpVector();
    Map.Face=Basis.RotateVector({-.8,-.6*Side,0.});
    const auto N=Map.Face.GetSafeNormal2D();
    FVector Position{-105100.,-39987.,88.};
    Map.Point=Position+Basis.RotateVector({194.,53.*Side,Map.Origin});
    if (Case=="gap") Map.Point+=Map.Face*(-10.);
    Drive.Vx=-13.*N.X;
    Drive.Vy=-13.*N.Y;
    Drive.YawRate=0.;
    // Независимый замер по всем вершинам P35M до удара.
    PosadkaDamage::Field Sheet;
    if (!Body.Panels().BuildLive(0,Body.Grid,Sheet)) throw std::runtime_error("sheet");
    const auto Pose=Body.Panels().Get(0,{});
    const auto Tangent=FVector::CrossProduct(Map.Up,Map.Face);
    double Gap=1.e9;
    int Inside=0;
    for (auto V:Vertices)
    {
        const auto D=Sheet.At({100.*V.Z,-100.*V.X,100.*V.Y});
        V=Pose.Origin+Pose.Apply(V+Vec{-D.Y,D.Z,D.X}*.01);
        const auto Q=Position+Basis.RotateVector({100.*V.Z,-100.*V.X,100.*V.Y})-Map.Point;
        const double T=FVector::DotProduct(Q,Tangent);
        if (std::abs(T)>Map.HalfSpan || V.Y*100.<Map.Low) continue;
        const bool Raised=Map.Post && !Map.Separate && std::abs(T-Map.Post)<=7.;
        if (V.Y*100.>(Raised ? Map.PostTop:Map.High)) continue;
        const double Depth=10.*(FVector::DotProduct(Q,Map.Face)+Map.Recess);
        Gap=std::min(Gap,Depth);
        Inside+=Depth<=0.;
    }
    Car.MoveSwept(Position,-N);
    if (Car.ImpactAudio.Hits!=1 || !Body.Shell().Active()) throw std::runtime_error("second hit");
    if (Case!="high" && (std::abs(Car.Half-.09)>.001 || std::abs(Car.Measured.Z-.35)>.001))
        throw std::runtime_error("changed rail");
    for (int I=0;I<3;++I) Step(Body,Road);
    Record Result{Pitch(Body),Body.Panels().Broken(0),Drive.Tyres.Mask,{},Body.Shell().Positions()};
    for (int I=0;I<4;++I) Result.Air[I]=Drive.Tyres.Air[I];
    for (int I=3;I<12;++I) Step(Body,Road);
    if (Save) Export(Body,Src,Out/"36");
    std::cout<<Case<<','<<Side<<','<<Tilt<<','<<Map.Rays<<','<<100.*Car.Measured.Z<<','<<200.*Car.Half<<',';
    if (Gap<1.e9) std::cout<<Gap;
    std::cout<<','<<Inside<<','<<Result.Angle<<','<<Result.Mask<<','<<Pitch(Body)<<','
             <<Body.Panels().Broken(0)<<','<<Result.Tyres<<'\n';
    if ((Inside>0)!=(Case=="post" || Case=="high")) throw std::runtime_error("invalid fixture");
    return Result;
}
}

int main(int argc,char** argv)
try
{
    using namespace HoodSweep;
    if (argc<3 || argc>4) return 2;
    const auto Vertices=DebrisFixture::Mesh(fs::path(argv[1])/"torp_1.p35");
    Surface Road;
    Road.Samples=PosadkaPanels::SampleSkin(Vertices);
    std::cout<<std::setprecision(10)<<"case,side,tilt,rays,centre_cm,height_cm,gap_mm,vertices_inside,"
        "pitch_27,mask_27,pitch_36,mask_36,tyres\n";
    int Errors=0;
    for (int Side:{1,-1}) for (int Tilt:{0,1,-1})
    {
        const auto Replay=[&](const char* Name){return Run(Road,Vertices,argv[1],argc==4 ? argv[3]:"",Side,Tilt,Name);};
        const auto Control=Replay("low");
        for (std::string_view Case:{"post","opposite","short","nearby","behind","gap","high"})
        {
            const auto R=Replay(Case.data());
            if (Case=="gap" || Case=="high") continue;
            if (R.Tyres!=Control.Tyres || R.Air!=Control.Air) throw std::runtime_error("tyre impulse");
            for (std::size_t J=0;J<Control.Frame.size();++J)
                if ((R.Frame.at(J)-Control.Frame[J]).Squared()!=0.) throw std::runtime_error("frame impulse");
            const double D=std::abs(Control.Angle-R.Angle);
            if (Case=="post") Errors+=D<1. && R.Mask==Control.Mask;
            else if (D>.0001 || R.Mask!=Control.Mask) throw std::runtime_error("phantom impact");
        }
    }
    if (Errors && std::string_view(argv[2])!="baseline") throw std::runtime_error("missed stepped edge");
    return 0;
}
catch (const std::exception& Error)
{
    std::cerr<<Error.what()<<'\n';
    return 1;
}
