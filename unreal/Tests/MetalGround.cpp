// Из unreal/ c++ -std=c++20 -Wall -Wextra -Wshadow -Werror -O3 Tests/MetalGround.cpp -o Saved/MetalGround
// Saved/MetalGround Content/PosadkaData [--moving] [Saved/BrakeReview/wheels] > Saved/Profile.csv
// Проверка голого обода без замятий. Плоский участок, см, углы в радианах.
#include "../Source/Posadka35/PosadkaTyreSeat.h"
#include "BeadRig.h"
#include "../Source/PosadkaBake/Private/P35RimFittings.h"
#include "../Source/PosadkaBake/Private/P35RimBarrel.h"
#include "../Source/PosadkaBake/Private/P35NivaRim.h"
#include "../Source/PosadkaBake/Private/P35MatizWheel.h"
#include "../Source/PosadkaBake/Private/P35TyreFlex.h"
#include "../Source/PosadkaBake/Private/P35WheelCarrier.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <map>
#include <string_view>

namespace
{
using PosadkaDamage::Point;
using PosadkaBake::FSection;
using PosadkaBake::FRefinedSection;
using Bytes=std::vector<std::uint8_t>;
using BeadTest::Check;
namespace fs=std::filesystem;

std::string Name(int Id,int I)
{
    using namespace PosadkaLineup;
    if (Offroad(Id)) return PosadkaNiva::Rim(I%2,2);
    if (Rim14(Id)) return PosadkaFactory::TwelveRim(I);
    if (SamaraRim(Id)) return PosadkaFactory::Samara(I,2);
    if (Id==Matiz) return PosadkaFactory::Compact(I,2);
    if (DaewooCover(Id)) return PosadkaFactory::Daewoo(Id==Tico,I,2);
    const auto Base=Cars[Id].Source;
    return std::string(Base ? Cars[Base].Spec.Type : "saray")+"_wheel_"+(I<2 ? "f" : "r")+(I%2 ? "r" : "l");
}

Bytes Read(const fs::path& Path,std::vector<FSection>& Parts)
{
    std::ifstream In(Path,std::ios::binary);
    Bytes Data{std::istreambuf_iterator<char>(In),{}};
    if (const auto Error=PosadkaBake::Parse(Data,Parts)) throw std::runtime_error(Path.string()+": "+Error);
    return Data;
}

// При наличии ранее запечённых P35M сравниваем именно металлические секции
// с повторной сборкой. Индексы, все вершины, метки, материал, UV и нормали.
void Compare(const fs::path& Path,const std::vector<FSection>& Parts,int Skip)
{
    std::vector<FSection> Other;
    const auto Data=Read(Path,Other);
    Check(Other.size()==Parts.size(),"different section count");
    for (std::size_t J=0;J<Parts.size();++J)
    {
        if (int(J)==Skip) continue;
        const auto& A=Parts[J];
        const auto& B=Other[J];
        if (A.Material!=B.Material || A.NumVertices!=B.NumVertices || A.NumIndices!=B.NumIndices ||
            std::memcmp(A.Vertices,B.Vertices,A.NumVertices*sizeof(PosadkaBake::FVertex)) ||
            std::memcmp(A.Indices,B.Indices,A.NumIndices*sizeof(std::uint32_t)))
            throw std::runtime_error(Path.string()+" section "+std::to_string(J)+": metal mismatch");
    }
}

bool Split(int Id,int I,std::vector<FRefinedSection>& Storage,std::vector<FSection>& Disc)
{
    using namespace PosadkaBake;
    using namespace PosadkaLineup;
    const int K=I%2,D=PosadkaFactory::Diameter(true);
    if (Offroad(Id)) return NivaRim::Build(K,D,Storage,Disc);
    if (Rim14(Id)) return MatizRim::BuildTwelve(K,Storage,Disc);
    if (SamaraRim(Id)) return MatizRim::Build<SamaraBase>(K,D,Storage,Disc);
    if (Id==Matiz) return MatizRim::Build(K,D,Storage,Disc);
    if (Id==Tico) return MatizRim::Build<Tico>(K,D,Storage,Disc);
    if (Id==Lanos) return MatizRim::Build<Lanos>(K,D,Storage,Disc);
    return false;
}

// Выпуклая опора треугольной сетки при любом угле вокруг Y достигается
// в одной из вершин. Оставляем максимальный R для каждого исходного Y.
using Rows=std::map<double,double>;
Rows Load(const fs::path& Dir,const fs::path& Other,int Id,int I,double Flange)
{
    using namespace PosadkaBake;
    const bool Separate=PosadkaLineup::SplitRims(Id);
    const auto File=Name(Id,I);
    std::vector<FSection> Parts;
    std::vector<FRefinedSection> Storage;
    FRefinedSection Trim,Wheel[2],Barrel,Fittings;
    Bytes Data;
    if (Separate)
    {
        Check(Split(Id,I,Storage,Parts) && Parts.size()==3,"stamp");
        Check(RimFittings::Mark(File,Parts,Fittings),"fittings");
        Parts[2]=Fittings.View(1);
    }
    else
    {
        Data=Read(Dir/"meshes"/(File+".p35"),Parts);
        Check(WheelTrim::Bake(File,Parts,Trim),"wheel trim");
        if (Id)
        {
            Check(Parts.size()==1 && TyreFlex::StockWheelSections(Parts[0],File.starts_with("klassik_"),Wheel),"split wheel");
            Check(RimBarrel::Close(File,true,Wheel[0].View(1),Barrel),"open barrel");
            Parts={Barrel.View(1),Wheel[1].View(1)};
        }
        else Check(Parts.size()==4 && Parts[0].Material==13,"wagon tyre");
    }
    FRefinedSection Carrier;
    if (Id)
    {
        auto& Rim=Parts[Separate ? 2 : 0];
        Check(WheelCarrier::Fit(File,!Separate,Rim,Carrier),"hub carrier");
        Rim=Carrier.View(Rim.Material);
    }
    const int Skip=Separate ? -1 : Id ? 1 : 0;
    if (!Other.empty()) Compare(Other/(File+".p35"),Parts,Skip);
    Rows R;
    double Radius=0.;
    for (std::size_t K=0;K<Parts.size();++K)
    {
        if (int(K)==Skip) continue;
        const auto& P=Parts[K];
        for (unsigned J=0;J<P.NumIndices;++J)
        {
            const auto A=P.Vertex(P.IndexAt(J));
            const double D=std::hypot(double(A.Position[0]),double(A.Position[2]));
            auto& Limit=R[A.Position[1]];
            Limit=std::max(Limit,D);
            Radius=std::max(Radius,D);
        }
    }
    Check(std::abs(Radius-Flange)<1.e-5,"factory radius");
    return R;
}

Point X(Point A,double T)
{
    return {A.X,A.Y*std::cos(T)-A.Z*std::sin(T),A.Z*std::cos(T)+A.Y*std::sin(T)};
}
Point Y(Point A,double T)
{
    return {A.X*std::cos(T)+A.Z*std::sin(T),A.Y,A.Z*std::cos(T)-A.X*std::sin(T)};
}
Point Z(Point A,double T)
{
    return {A.X*std::cos(T)-A.Y*std::sin(T),A.Y*std::cos(T)+A.X*std::sin(T),A.Z};
}

int Main(const fs::path& Dir,const fs::path& Other,bool Moving)
{
    int Tests=0,Before=0,After=0,Wrong=0,Unloaded=0,Stale=0;
    double Best=0.,Worst=0.,Magnitude=0.;
    std::cout<<std::setprecision(10)<<"id,corner,wheel,grade,bank,pitch,roll,steer,camber,axis_up,up_dot_n,"
        "radius_true_mm,radius_formula_mm,before_mm,after_mm,abs_axis_mm,stroke_mm,supported,prior_stroke_mm,prior_supported,stale_xy_mm\n";
    for (int Id=0;Id<PosadkaLineup::Count;++Id)
    for (int I=0;I<4;++I)
    {
        const int Side=I%2 ? 1 : -1;
        BeadTest::Rig Rig(Id,Side,0,BeadTest::Impact::Stock);
        auto& D=Rig.D;
        D.Vx=0.;
        auto& T=D.Tyres;
        T.Belt[I].Wear=1.;
        T.Belt[I].Damage.fill(1.f);
        T.RimScale=PosadkaLineup::WheelScale(Id);
        Check(T.Bare(I),"no flange");
        const auto File=Name(Id,I);
        const auto Profile=Load(Dir,Other,Id,I,T.Flange(I));
        const auto H=PosadkaDamage::StockHub(Id,I);
        const auto Width=PosadkaLineup::WheelWidthScale(Id);
        for (double Grade:{-.05,0.,.05})
        for (double Bank:{-.04,0.,.04})
        for (double Pitch:{-.025,0.,.025})
        for (double Roll:{-.04,0.,.04})
        for (double Input:{-.74,0.,.74})
        for (double Setup:{0.,.10,.20})
        {
            if (I>=2 && Input!=0.) continue;
            D.Steer=Input;
            const double Turn=I<2 ? D.WheelAngle(H.Y*.01) : 0.;
            const double Camber=Side*Setup;
            const Point N=Y(X({0.,0.,1.},-Bank),-Grade);
            // Общий Yaw сокращён вращением всей сцены вокруг Z.
            const double Yaw=Moving ? .005 : 0.;
            const auto Tilt=[&](Point V){return Z(Y(X(V,-Bank-Roll),-Grade-Pitch),Yaw);};
            const auto Hub=[&](Point V){return Tilt(Z(X(V,Camber),Turn));};
            const Point Up=Tilt({0.,0.,1.});
            const double Cos=Up.Dot(N),Axis=Hub({0.,1.,0.}).Dot(N);
            // Независимая проекция всех вершин. Усреднения по углу колеса нет.
            const double NS=Hub({1.,0.,0.}).Dot(N),NC=Hub({0.,0.,1.}).Dot(N);
            const double Radial=T.RimScale*std::hypot(NS,NC);
            double Truth=0.;
            for (const auto& [A,R]:Profile) Truth=std::max(Truth,R*Radial-A*Width*Axis);
            const double Reach=PosadkaTyres::RimPlane::Reach(T,Id,I,Axis);
            Check(std::abs(Reach-Truth)<.0001,"profile mismatch");
            // Центр кузова опущен на 2,3 см. Вертикальный луч проходит через
            // проекцию узла при местном Z=0, как в APosadkaCar::Step.
            const double Previous=Moving ? std::exp(14.*PosadkaDrive::StepTime) : 1.;
            const auto Probe=Y(X({H.X,H.Y,0.},-Bank-Previous*Roll),-Grade-Previous*Pitch);
            const auto O=Tilt({H.X,H.Y,0.})+Point{Moving ? 12.5 : 0.,0.,-2.3};
            const double RoadZ=Probe.Z-Probe.Dot(N)/N.Z;
            const Point Contact{Probe.X,Probe.Y,RoadZ};
            const double Old=PosadkaTyres::MetalHeight(T,Id,I,Camber);
            const double Previously=(RoadZ-H.Z+Old-O.Z)/Up.Z;
            const auto Stroke=[&](double Support){return PosadkaTyres::RimPlane::Stroke(Support,(O-Contact).Dot(N),Cos,H.Z);};
            const auto Gap=[&](double Travel)
            {
                return 10.*((O+Up*(H.Z+Travel)).Dot(N)-Truth);
            };
            const double Bare=Stroke(Reach),A=Gap(Previously),B=Gap(Bare);
            const double Abs=Gap(Stroke(PosadkaTyres::MetalHeight(T,Id,I,std::asin(Axis))));
            const auto Within=[&](double V){return V>=-100.*D.Rebound() && V<=100.*D.Compression();};
            const bool Touch=Within(Bare);
            const double Frozen=Gap((Reach-(O.Z-RoadZ)*N.Z)/Cos-H.Z);
            std::cout<<Id<<','<<I<<','<<File<<','<<Grade<<','<<Bank<<','<<Pitch<<','<<Roll<<','
                <<Turn<<','<<Camber<<','<<Axis<<','<<Cos<<','<<10.*Truth<<','<<10.*Reach<<','
                <<A<<','<<B<<','<<Abs<<','<<10.*Bare<<','<<Touch<<','<<10.*Previously<<','<<Within(Previously)
                <<','<<Frozen<<'\n';
            ++Tests;
            if (!Touch) {++Unloaded;continue;}
            Before+=A<-.001; After+=B<-.001; Wrong+=Abs<-.001; Stale+=Frozen<-.001;
            Magnitude=std::max(Magnitude,std::abs(B));
            Best=std::max(Best,A); Worst=std::min(Worst,A);
        }
    }
    std::cerr<<Tests<<" total, "<<Unloaded<<" outside travel; reachable before "<<Before
        <<" min/max "<<Worst<<"/"<<Best<<" mm; abs projection "<<Wrong
        <<"; stale probe XY "<<Stale<<"; after "<<After<<" peak "<<Magnitude<<" mm\n";
    Check(Tests==PosadkaLineup::Count*1944 && Before>0 && Wrong>0,"incomplete matrix");
    return After || Magnitude>.001;
}
}
int main(int Count,char** Args)
try
{
    if (Count<2 || Count>4) return 2;
    const bool Moving=Count>=3 && std::string_view(Args[2])=="--moving";
    if (Count==4 && !Moving) return 2;
    return Main(Args[1],Count>2+Moving ? Args[2+Moving] : "",Moving);
}
catch(const std::exception& E){std::cerr<<E.what()<<'\n';return 1;}
