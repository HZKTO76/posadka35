// c++ -std=c++20 -O2 Tests/LeafAperture.cpp -o LeafAperture
// ./LeafAperture Content/PosadkaData/runtime Saved/DoorReview/fleet
#include "DebrisFixture.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <iomanip>
#include <numbers>
#include <memory>

namespace
{
using namespace PosadkaPanels;
using PosadkaDamage::Bodies;
using PosadkaDamage::Field;
using PosadkaDamage::Point;
using DebrisFixture::Cloud;
namespace fs=std::filesystem;
constexpr double Dt=1./120.;

struct Scenario
{
    int Model,Id;
    Vec At,Normal;
    double First;
    Scenario(int M,int I,double V):Model(M),Id(I),First(V) {
        auto H=Cut[M];
        const double S=I%2 ? -1.:1.;
        const double L=I<10 ? H.Middle:H.Back, R=I<10 ? H.Front:H.Middle;
        At=I==12 ? Vec{.0,H.Bottom+.07,-Shapes[M].DeckEdge+.03}:Vec{S*H.Side,.57,L+.18*(R-L)};
        Normal=I==12 ? Vec{0.,0.,1.}:Vec{-S,0.,0.};
    }
    void Hit(Bodies& Car,double Speed,double Radius,double Slide) const {
        Car.Shell().Hit(At,Normal,Speed,Radius,Slide);
        Car.Panels().Hit(Model,At,Normal,Speed,Radius,Slide);
    }
    bool Empty(Pose R) const {
        const auto& H=Cut[Model];const bool Boot=Id==12;
        const double S=Id%2?-1.:1.;
        double Y1=Boot?H.Top:H.Roof,Y0=Boot?H.Bottom:.205;
        double Z1=Boot?-Shapes[Model].DeckEdge:Id<10?H.Middle:H.Back,Z0=Boot?H.Deck:Id<10?H.Front:H.Middle;
        Vec Center{Boot?0.:S*(H.Side-.042),(Y0+Y1)*.5,(Z0+Z1)*.5};
        Vec Half{Boot?H.DeckHalf:.071,(Y1-Y0)*.5,(Z0-Z1)*.5};
        LeafContact Strike;
        return !Strike.Locate(R,At,Normal,.045,Boot,Center,Half,H.Belt);
    }
};

struct State
{
    int Mask=0,Mode=0;
    bool Empty=false,Live=false;
    double Angle=0.,Travel=0.;
    Field Shape,Shell;
};
Point Local(Vec P){return {100.*P.Z,-100.*P.X,100.*P.Y};}
void Advance(Bodies& Car,int Count){
    for (int I=0;I<Count;++I)
    {
        Car.Shell().Step(Dt);
        Car.Panels().Step(Dt,Car.Shell(),{});
    }
}
void Save(Bodies& Car,const Scenario& S, State& D) {
    auto& Rack=Car.Panels();
    const auto T=Rack.Get(S.Id,{});
    D.Mask=Rack.Broken(S.Id);D.Mode=T.Mode;D.Empty=S.Empty(T);
    D.Angle=std::acos(std::clamp(T.Forward.Z,-1.,1.))*180./std::numbers::pi;
    D.Travel=1000.*Norm(T.Origin+T.Apply(S.At)-S.At);
    if(!Car.Refresh())throw std::runtime_error("grid");
    D.Shell.Texels=Car.Grid.Texels;
    D.Live=Rack.HasLive(S.Id)&&Rack.BuildLive(S.Id,Car.Grid,D.Shape);
    if (!D.Live) throw std::runtime_error("expected hinged panel");
}

struct Result {double Median,P95,Peak,Chassis;int Scratch;};
Result Compare(const Cloud& Mesh,const State& A,const State& B){
    std::vector<double> Diff; double Chassis=0.;int Scratch=0;
    for(auto P:Mesh){
        auto V=Local(P);
        const double D=10.*(A.Shape.At(V)-B.Shape.At(V)).Length();
        if(!std::isfinite(D))throw std::runtime_error("shape");
        Diff.push_back(D);
        Chassis=std::max(Chassis,10.*(A.Shell.At(V)-B.Shell.At(V)).Length());
    }
    std::sort(Diff.begin(),Diff.end());
    for(int K=Field::Band;K<3*Field::Band;++K)Scratch+=A.Shape.Texels[K].A!=B.Shape.Texels[K].A;
    return {Diff[Diff.size()/2],Diff[Diff.size()*95/100],Diff.back(),Chassis,Scratch};
}
bool Run(Bodies& Car,int Variant,const Scenario& S,const Cloud& Mesh){
    // Через 300 мс повторяем удар по кузову в освободившемся проёме.
    constexpr int Start=36,End=52;
    State First,Weak,Strong;
    for(double V:{8.,14.}){
        Car.Repair();
        if (Car.Panels().Active() || Car.Panels().Broken(S.Id)) throw std::runtime_error("repair");
        S.Hit(Car,S.First,.23,0.);
        Advance(Car,Start);
        Save(Car,S,First);
        S.Hit(Car,V,.045,V==8.?-4.:4.);
        Advance(Car,End-Start);
        Save(Car,S,V==8.?Weak:Strong);
    }
    // Проверяем все каналы, включая нормали и маски, а не только
    // положение вершин в локальных координатах.
    const bool Equal=Weak.Shape.Texels.size()==4*Field::Band &&
        Weak.Shape.Texels.size()==Strong.Shape.Texels.size() &&
        std::memcmp(Weak.Shape.Texels.data(),Strong.Shape.Texels.data(),4*Field::Band*sizeof(PosadkaDamage::Pixel))==0;
    const auto D=Compare(Mesh,Weak,Strong);
    const bool Stable=First.Mask==1 && Weak.Mask==1 && Strong.Mask==1 &&
        First.Mode==1 && Weak.Mode==1 && Strong.Mode==1 && First.Empty &&
        First.Live && Weak.Live && Strong.Live && First.Travel>150. &&
        Equal && D.Peak<.01 && D.Scratch==0 && D.Chassis>1.;
    Car.Repair();
    const auto& Rack=Car.Panels();
    if (Rack.Active() || Rack.Broken(S.Id) || Rack.HasLive(S.Id) || Rack.Frozen(S.Id))
        throw std::runtime_error("stale leaf after repair");
    std::cout<<Variant<<','<<S.Model<<','<<S.Id<<','<<S.First<<','<<Start<<','<<End<<','<<Mesh.size()
             <<','<<First.Mask<<','<<Weak.Mask<<','<<Strong.Mask<<','<<First.Mode<<','<<Weak.Mode<<','<<Strong.Mode
             <<','<<First.Empty<<','<<First.Angle<<','<<First.Travel<<','<<(First.Live&&Weak.Live&&Strong.Live)
             <<','<<D.Median<<','<<D.P95<<','<<D.Peak<<','<<D.Chassis<<','<<D.Scratch<<','<<Stable<<'\n';
    return Stable;
}
}
int main(int argc,char** argv){
    if(argc!=3)return 2;
    int Present=0,Missing=0,Failed=0;
    std::cout<<"variant,profile,leaf,speed,repeat,finish,vertices,mask0,mask8,mask14,mode0,mode8,mode14,empty,angle_deg,travel_mm,live,median_mm,p95_mm,peak_mm,shell_mm,scratch,pass\n"<<std::setprecision(10);
    for(int V=0;V<PosadkaLineup::Count;++V){
        const auto& Entry=PosadkaLineup::Cars[V];
        auto Car=std::make_unique<Bodies>();
        const int Model=Profile(V,Entry.Base);
        const auto Path=fs::path(argv[1])/(std::string(Bodies::File(Entry.Base))+".soft");
        if(!Car->Load(Entry.Base,DebrisFixture::Read(Path))||!Car->Select(Entry.Base,V))throw std::runtime_error(Path.string());
        for(int I=8;I<=12;++I){
            if((Model==7||Model==8||Model==13)&&(I==10||I==11)){
                Car->Repair();
                const Scenario MissingDoor(Model,I,14.);
                MissingDoor.Hit(*Car,14.,.23,0.);
                Advance(*Car,36);
                const auto& Rack=Car->Panels();
                if (Rack.Broken(I) || Rack.Get(I,{}).Mode || Rack.HasLive(I) || Rack.Frozen(I))
                    throw std::runtime_error("rear door on a three-door car");
                ++Missing;
                continue;
            }
            const auto File=fs::path(argv[2])/std::to_string(V)/(std::string(Bodies::File(Entry.Source))+"_"+std::to_string(I+2)+".p35");
            const auto Mesh=DebrisFixture::Mesh(File);
            const double Speed=I==12?13.:14.;
            ++Present;
            if(!Run(*Car,V,Scenario(Model,I,Speed),Mesh))++Failed;
        }
        std::cout.flush();
    }
    std::cerr<<Present<<" hinged parts, "<<Missing<<" absent, "<<Failed<<" failures\n";
    return !std::cout || Present!=112 || Missing!=8 || Failed;
}
