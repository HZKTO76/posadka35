// python3 -B Tests/PillarSweep.py --hood Saved/Coachwork/3
// Настоящие MoveSwept и Crash с заданным первым касанием бокса и лучами
// против ступенчатой грани. Размеры World в см, вершины и нагрузки в м.
#include "ImpactMesh.h"
#include <iomanip>
#include <numbers>
#include <span>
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

// The comparison also runs on the original line-only World.
template<class T> concept CountsSpans=requires(const T& W){W.SpanBoxes;};

struct Record
{
    double Angle=0.;
    int Mask=0;
    unsigned Tyres=0;
    std::array<double,4> Air{};
    Cloud Frame;
    double FinalAngle=0.;
    int FinalMask=0;
    double Gap=0.;
    int Inside=0,Rays=0,Boxes=-1;
};

struct Ridge
{
    double Degrees=0.,Offset=22.,Width=14.,HalfSpan=55.;
};

Record Run(const Surface& Road,const Cloud& Vertices,const fs::path& Src,const fs::path& Out,
           int Side,int Tilt,std::string_view Case,Ridge Post,
           const std::function<void(APosadkaCar&,FVector,FQuat)>& Follow={})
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
    const bool Reach=Post.HalfSpan>55.;
    const bool Save=Side==1 && Tilt==0 && Case=="post" && !Out.empty() && (Reach || !Post.Degrees || Post.Degrees==45. || Post.Degrees==81. || Post.Degrees==89.);
    if (Save && Post.Degrees!=89.) Export(Body,Src,Out/"24");

    auto& Map=Car.Map;
    Map.Local=true;
    Map.HalfSpan=Post.HalfSpan;
    Map.Low=26.;
    Map.High=Case=="high" ? 152.:44.;
    Map.Origin=28.;
    Map.Separate=Case=="nearby";
    Map.Recess=Case=="behind" ? 4.:0.;
    Map.PostHalf=Post.Width*.5;
    Map.Post=Case=="low" || Case=="high" ? 0. : (Case=="opposite" ? Post.Offset:-Post.Offset)*Side;
    if (Case=="short") Map.PostTop=110.;
    Drive.Yaw=.63;
    Drive.Pitch=.06*Tilt;
    Drive.Roll=.08*Tilt;
    Car.Body->pose.rotation=FQuat(FVector::ForwardVector,.025*Tilt);
    const auto Basis=Car.RoadRotation().Quaternion()*Car.Body->pose.rotation;
    Map.Up=Basis.GetUpVector();
    const double A=Post.Degrees*std::numbers::pi/180.;
    Map.Face=Basis.RotateVector(Post.Degrees ? FVector{-std::cos(A),-std::sin(A)*Side,0.}:FVector{-.8,-.6*Side,0.});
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
        const bool Raised=Map.Post && !Map.Separate && std::abs(T-Map.Post)<=Map.PostHalf;
        if (V.Y*100.>(Raised ? Map.PostTop:Map.High)) continue;
        const double Depth=10.*(FVector::DotProduct(Q,Map.Face)+Map.Recess);
        Gap=std::min(Gap,Depth);
        Inside+=Depth<=0.;
    }
    Car.MoveSwept(Position,-N);
    if (Car.ImpactAudio.Hits!=1 || !Body.Shell().Active()) throw std::runtime_error("second hit");
    if (Case!="high" && (std::abs(Car.Half-.09)>.001 || std::abs(Car.Measured.Z-.35)>.001))
        throw std::runtime_error("changed rail");
    if (Follow) {Follow(Car,Position,Basis);return {};}
    for (int I=0;I<3;++I) Step(Body,Road);
    Record Result{Pitch(Body),Body.Panels().Broken(0),Drive.Tyres.Mask,{},Body.Shell().Positions()};
    for (int I=0;I<4;++I) Result.Air[I]=Drive.Tyres.Air[I];
    if (Save && Reach)
    {
        auto Copy=std::make_unique<Bodies>(Body);
        Export(*Copy,Src,Out/"27");
    }
    for (int I=3;I<12;++I) Step(Body,Road);
    Result.FinalAngle=Pitch(Body);
    Result.FinalMask=Body.Panels().Broken(0);
    if (Save) Export(Body,Src,Out/"36");
    if (Reach)
    {
        Result.Inside=Inside;
        Result.Gap=Gap;
        Result.Rays=Map.Rays;
        Result.Boxes=[](const auto& W)
        {
            if constexpr (CountsSpans<decltype(W)>) return W.SpanBoxes;
            else return -1;
        }(Map);
        return Result;
    }
    if (Post.Degrees) std::cout<<Post.Degrees<<','<<Map.Post<<','<<Post.Width<<',';
    std::cout<<Case<<','<<Side<<','<<Tilt<<','<<Map.Rays<<','<<100.*Car.Measured.Z<<','<<200.*Car.Half<<',';
    if (Gap<1.e9) std::cout<<Gap;
    std::cout<<','<<Inside<<','<<Result.Angle<<','<<Result.Mask<<','<<Result.FinalAngle<<','
             <<Result.FinalMask<<','<<Result.Tyres<<'\n';
    if ((Inside>0)!=(Case=="post" || Case=="high")) throw std::runtime_error("invalid fixture");
    return Result;
}

}

#include "HoodSlide.inl"
#include "HoodSpan.inl"

namespace HoodSweep
{
// A 2.2 m rail lets us sweep the raised edge all the way to the hinges.
// The reference is the full deformed hood immediately before MoveSwept.
// Run both sides, posts of both widths, plus an empty rail and a separate
// collider at exactly the same location for each case.
int CheckReach(const Surface& Road,const Cloud& Mesh,const fs::path& Src,const fs::path& Out)
{
    struct Placement {int Angle,Offset;};
    constexpr Placement Cases[]={
        {81,85},{82,85},{82,93},{82,97},{83,90},{83,93},{83,97},{83,100},
        {84,98},{85,71},{85,100},{86,100},{87,99},{87,100}
    };
    int Missed=0;
    std::cout<<"angle_deg,post_cm,width_cm,side,vertices_inside,gap_mm,rays,low_rays,separate_rays,"
               "pitch_27,control_27,delta_27,pitch_36,control_36,delta_36,mask_27,mask_36,hit,hold_queries,hold_hits,fold_mm,inside_36,gap_36_mm\n";
    for (const auto [Angle,Offset]:Cases) for (int Width:{4,6}) for (int Side:{1,-1})
    {
        const Ridge Post{double(Angle),double(Offset),double(Width),110.};
        const bool Save=Side==1 && !Out.empty() && ((Angle==83 && Offset==90) ||
            (Width==4 && ((Angle==82 && Offset==93) || (Angle==85 && Offset==71) || (Angle==87 && Offset==99))));
        const auto Path=!Save ? fs::path{} :
            Out/(std::to_string(Angle)+"-"+std::to_string(Offset)+"-"+std::to_string(Width));
        const auto Trial=[&](std::string_view Name){return Run(Road,Mesh,Src,Path,Side,0,Name,Post);};
        const auto Low=Trial("low"),Near=Trial("nearby"),Hit=Trial("post");
        if (Low.Inside || Near.Inside || !Hit.Inside || !(Hit.Gap<0.))
            throw std::runtime_error("unverified post overlap");
        for (const auto* R:{&Hit,&Near})
        {
            if (R->Tyres!=Low.Tyres || R->Air!=Low.Air || R->Frame.size()!=Low.Frame.size())
                throw std::runtime_error("unexpected tyre or frame change");
            for (std::size_t I=0;I<Low.Frame.size();++I)
                if ((R->Frame[I]-Low.Frame[I]).Squared()!=0.) throw std::runtime_error("frame impulse");
        }
        if (Near.Mask!=Low.Mask || Near.FinalMask!=Low.FinalMask ||
            Near.Angle!=Low.Angle || Near.FinalAngle!=Low.FinalAngle)
            throw std::runtime_error("unrelated collider changed the hood");
        const double Early=Hit.Angle-Low.Angle,Late=Hit.FinalAngle-Low.FinalAngle;
        if (!std::isfinite(Early) || !std::isfinite(Late)) throw std::runtime_error("invalid hinge rotation");
        const bool Found=std::abs(Early)>.0001 || std::abs(Late)>.0001 ||
                         Hit.Mask!=Low.Mask || Hit.FinalMask!=Low.FinalMask;
        Missed+=!Found;
        // Re-run holding the chassis in place. The two branches share
        // the initial impulse. Only the second allows sustained contact.
        const auto Free=SlidingTrial::Drive(Road,Mesh,Src,Side,0,Post,"clear",120,{});
        const auto Held=SlidingTrial::Drive(Road,Mesh,Src,Side,0,Post,"still",120,
            Save ? Path/"held" : fs::path{});
        const double Fold=SlidingTrial::Compare(Free,Held);
        if (!std::isfinite(Fold) || Fold>220.001 || (!Found && (Fold || Held.Queries)))
            throw std::runtime_error("unexpected sustained load");
        std::cout<<Angle<<','<<-Side*Offset<<','<<Width<<','<<Side<<','<<Hit.Inside<<','<<Hit.Gap<<','
                 <<Hit.Rays<<','<<Low.Rays<<','<<Near.Rays<<','<<Hit.Angle<<','<<Low.Angle<<','<<Early
                 <<','<<Hit.FinalAngle<<','<<Low.FinalAngle<<','<<Late<<','<<Hit.Mask<<','
                 <<Hit.FinalMask<<','<<Found<<','<<Held.Queries<<','<<Held.Hits<<','<<Fold<<','<<Held.Inside<<',';
        if (Held.Gap<1.e5) std::cout<<Held.Gap;
        std::cout<<'\n';
    }
    std::cerr<<Missed<<" missed far posts\n";
    return std::cout.flush() ? 0:1;
}
}

int main(int argc,char** argv)
try
{
    using namespace HoodSweep;
    if (argc>=4 && std::string_view(argv[3])=="--slide") return SlidingTrial::Check(argc,argv);
    if ((argc==4 || argc==5) && std::string_view(argv[3])=="--span")
        return SlidingTrial::Span(argv[1],argc==5 ? argv[4]:"");
    const bool Reach=argc>3 && std::string_view(argv[3])=="--reach";
    const bool Retry=argc>3 && std::string_view(argv[3])=="--retry";
    const bool Slide=Retry || (argc>3 && std::string_view(argv[3])=="--glance");
    const bool Narrow=Slide || (argc>3 && std::string_view(argv[3])=="--ridge");
    const int Last=Narrow || Reach ? 4:3;
    if (argc<Last || argc>Last+1) return 2;
    const fs::path Out=argc>Last ? argv[Last]:"";
    const auto Vertices=DebrisFixture::Mesh(fs::path(argv[1])/"torp_1.p35");
    Surface Road;
    Road.Samples=PosadkaPanels::SampleSkin(Vertices);
    if (Reach)
    {
        std::cout<<std::setprecision(10);
        return CheckReach(Road,Vertices,argv[1],Out);
    }
    if (Narrow) std::cout<<"angle_deg,post_cm,width_cm,";
    std::cout<<std::setprecision(10)<<"case,side,tilt,rays,centre_cm,height_cm,gap_mm,vertices_inside,"
        "pitch_27,mask_27,pitch_36,mask_36,tyres\n";
    int Errors=0;
    // Угол нормали к продольной оси, смещение и полная ширина стойки в см.
    const Ridge Posts[]={{40.,25.,4.},{42.,19.,6.},{45.,19.,4.},{47.,18.5,4.},{50.,27.5,6.},
                         {52.,27.5,6.},{55.,25.,4.},{57.,31.,6.},{70.,19.,4.},{85.,6.5,4.}};
    const Ridge Sliding[]={{81.,9.,4.},{83.,42.5,4.},{84.,21.5,4.},{85.,17.5,4.},
                           {86.,52.,4.},{87.,12.,4.},{88.,41.,4.},{88.,40.,6.}};
    const Ridge Gaps[]={{86.,30.,4.},{86.,20.,4.},{89.,37.5,4.},
                        {87.,40.,4.},{88.,51.,4.},{88.,51.5,6.}};
    const Ridge Standard[]={{}};
    const auto Cases=Retry ? std::span<const Ridge>(Gaps) :
                     Slide ? std::span<const Ridge>(Sliding) :
                     Narrow ? std::span<const Ridge>(Posts):std::span<const Ridge>(Standard);
    for (const auto Post:Cases)
    for (int Side:{1,-1}) for (int Tilt:{0,1,-1})
    {
        const auto Replay=[&](const char* Name){return Run(Road,Vertices,argv[1],Out,Side,Tilt,Name,Post);};
        const auto Control=Replay("low");
        for (std::string_view Case:{"post","opposite","short","nearby","behind","gap","high"})
        {
            if (Narrow && Case!="post" && Case!="opposite" && Case!="nearby") continue;
            const auto R=Replay(Case.data());
            if (Case=="gap" || Case=="high") continue;
            if (R.Tyres!=Control.Tyres || R.Air!=Control.Air) throw std::runtime_error("tyre impulse");
            for (std::size_t J=0;J<Control.Frame.size();++J)
                if ((R.Frame.at(J)-Control.Frame[J]).Squared()!=0.) throw std::runtime_error("frame impulse");
            const double D=std::abs(Control.Angle-R.Angle);
            if (Case=="post")
            {
                // При скольжении плечо силы мало. Угол после 25 мс сравниваем
                // с учётом проекции нормали, а через 100 мс проверяем расхождение.
                const double MinAngle=std::cos(Post.Degrees*std::numbers::pi/180.);
                // При касании со стороны петли момент может закрывать капот.
                if (Slide)
                {
                    Errors+=D<.025 || std::abs(R.FinalAngle-Control.FinalAngle)<.10;
                    continue;
                }
                Errors+=D<MinAngle && R.Mask==Control.Mask;
                if (Narrow) Errors+=R.FinalAngle-Control.FinalAngle<.25;
            }
            else if (D>.0001 || R.Mask!=Control.Mask || R.FinalMask!=Control.FinalMask ||
                     std::abs(R.FinalAngle-Control.FinalAngle)>.0001) throw std::runtime_error("phantom impact");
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
