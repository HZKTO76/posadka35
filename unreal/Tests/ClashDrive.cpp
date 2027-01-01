// №92. Из каталога unreal запустить ClashDrive Content/PosadkaData > clash-drive.csv.
// Читаем тот же P35M, что и PosadkaBake. Модель не заменяется габаритным ящиком.
#include "PosadkaClashRoad.h"
#include "PosadkaClashStage.h"
#include "PosadkaClashVan.h"
#include "../Source/PosadkaBake/Private/P35Mesh.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>

namespace
{
namespace Stage=PosadkaClash;
namespace Drive=PosadkaClash::Drive;
namespace Road=PosadkaClash::Road;
namespace Van=PosadkaClash::Van;
using Drive::Vehicle;
using PosadkaBend::Phase;
constexpr double Rad=std::numbers::pi/180.;
struct Point
{
    double X,Y,Z;
    auto operator<=>(const Point&) const=default;
};

std::vector<Point> Read(std::filesystem::path Path)
{
    if (std::filesystem::is_directory(Path)) Path/="meshes/dps.p35";
    std::ifstream Input(Path,std::ios::binary);
    assert(Input);
    const std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(Input),{});
    std::vector<PosadkaBake::FSection> Sections;
    assert(!PosadkaBake::Parse(Bytes,Sections));
    std::vector<Point> Body;
    for (const auto& Part:Sections)
        for (uint32_t I=0;I<Part.NumVertices;++I)
        {
            const auto V=Part.Vertex(I);
            Body.push_back({V.Position[0],V.Position[1],V.Position[2]});
        }
    assert(Body.size()>150000);
    std::sort(Body.begin(),Body.end());
    Body.erase(std::unique(Body.begin(),Body.end()),Body.end());
    return Body;
}

// Система осей FRotator, в том числе поперечный уклон и крен при ударе.
struct Basis
{
    Point Origin,A,B,C;
    explicit Basis(Vehicle V)
    {
        const double Y=V.Yaw*Rad,P=V.Pitch*Rad,R=V.Roll*Rad;
        const double CY=std::cos(Y),SY=std::sin(Y),CP=std::cos(P),SP=std::sin(P);
        const double CR=std::cos(R),SR=std::sin(R);
        Origin={V.X,V.Y,V.Z};
        A={CP*CY,CP*SY,SP};
        B={SR*SP*CY-CR*SY,SR*SP*SY+CR*CY,-SR*CP};
        C={-CR*SP*CY-SR*SY,SR*CY-CR*SP*SY,CR*CP};
    }
    Point Place(Point P) const
    {
        return {Origin.X+A.X*P.X+B.X*P.Y+C.X*P.Z,Origin.Y+A.Y*P.X+B.Y*P.Y+C.Y*P.Z,
                Origin.Z+A.Z*P.X+B.Z*P.Y+C.Z*P.Z};
    }
    Point Local(Point P) const
    {
        const auto Dot=[&](Point U){return U.X*(P.X-Origin.X)+U.Y*(P.Y-Origin.Y)+U.Z*(P.Z-Origin.Z);};
        return {Dot(A),Dot(B),Dot(C)};
    }
};

// Изгиб смещает лист и по X. Найти материал, оказавшийся на данной абсциссе.
double Sheet(Point Q,bool Hit)
{
    double A=Q.X-6.,B=Q.X;
    for (int I=0;I<13 && Hit;++I)
    {
        const double Mid=(A+B)*.5;
        if (Van::Detail::Metal(Mid,Q.Z,0.,true).X<Q.X) A=Mid;
        else B=Mid;
    }
    return Van::Detail::Metal((A+B)*.5,Q.Z,0.,Hit).Y;
}

void Contact(const std::vector<Point>& Body)
{
    const Basis A(Drive::Van(0.)),B(Drive::Patrol(0.));
    Point Corner{};
    Corner.Y=-10000.;
    for (const auto& P:Body)
    {
        const Point Q=A.Local(B.Place(P));
        if (Q.Y>Corner.Y) Corner=Q;
    }
    std::fprintf(stderr,"Corner %.4f %.4f %.4f cm\n",Corner.X,Corner.Y,Corner.Z);
    assert(std::abs(Corner.X-Drive::ImpactX)<.01 && std::abs(Corner.Y-Drive::ImpactY)<.01);
    double Depth=-100.,Time=0.,Clearance=100.,Ahead=100.;
    double Intact=100.,Closest=100.;
    Point Deep{},Near{};
    // 1 мс в области удара, включая интервалы между кадрами 30 Гц.
    for (int MS=-240;MS<=440;++MS)
    {
        const double T=.001*MS;
        Stage::Take Shot;
        Shot.Clock=T-Drive::Begin;
        const bool Hit=Stage::Visible(Shot,Stage::Crushed);
        assert(Hit!=Stage::Visible(Shot,Stage::Flat));
        const Basis Truck(Stage::Position(Shot,Stage::Coach)),Car(Stage::Position(Shot,Stage::Patrol));
        for (const Point& P:Body)
        {
            if (P.Y<30.) continue;
            const Point Q=Truck.Local(Car.Place(P));
            if (MS<=-5) Ahead=std::min(Ahead,-96.23-Q.Y);
            if (Q.Y+95.>Depth) {Depth=Q.Y+95.;Time=T;Deep=Q;}
            if (Q.Y<-99.) continue;
            // Выступ под порогом находится между колёсными арками.
            if (Q.Y>-95.) assert(Q.X>-69.5 && Q.X<29.5 && Q.Y<-80.);
            if (Q.Z<39.) continue;
            const double Gap=Sheet(Q,Hit)-Q.Y;
            if (MS==0) Closest=std::min(Closest,Sheet(Q,false)-Q.Y);
            if (!Hit) Intact=std::min(Intact,Gap);
            else if (Gap<Clearance) {Clearance=Gap;Near=Q;}
        }
    }
    std::fprintf(stderr,"Peak %.4f cm at %.3f s (%.2f %.2f %.2f), sheet %.4f cm (%.2f %.2f %.2f), approach %.3f cm\n",
        Depth,Time,Deep.X,Deep.Y,Deep.Z,Clearance,Near.X,Near.Y,Near.Z,Ahead);
    std::fprintf(stderr,"Gap pristine at impact %.4f cm, until swap %.4f cm\n",Closest,Intact);
    assert(Ahead>=0. && Time>0. && Time<.1 && Depth>7. && Depth<15.);
    assert(Closest<1.5 && Intact>=0. && Intact<2. && Clearance>0. && Clearance<2.);
}

bool Same(Vehicle A,Vehicle B)
{
    return A.X==B.X && A.Y==B.Y && A.Z==B.Z && A.Yaw==B.Yaw && A.Pitch==B.Pitch
        && A.Roll==B.Roll && A.Steer==B.Steer && A.Spin==B.Spin;
}

void Dynamics()
{
    for (int I=-5200;I<=3400;++I)
    {
        const double T=I*.001;
        for (auto Path:{Drive::Detail::Truck,Drive::Detail::Sedan})
        {
            constexpr double H=.00001;
            const auto A=Path(T-H),M=Path(T),B=Path(T+H);
            assert(std::abs((B.Body.X-A.Body.X)/(2.*H)-M.VX)<.001);
            assert(std::abs((B.Body.Y-A.Body.Y)/(2.*H)-M.VY)<.001);
            assert(M.VX>=-1.e-6 && std::hypot(M.VX,M.VY)<1210.);
            assert(std::abs(B.Body.Yaw-A.Body.Yaw)<2.*H*53.);
            if (T>.1) assert((B.VX-A.VX)/(2.*H)>-710. && B.VX-A.VX<1.e-6);
        }
        if (I>=0 && I<50)
        {
            const auto Truck=Drive::Detail::Truck(T),Car=Drive::Detail::Sedan(T);
            const auto Before=Drive::Detail::Sedan(0.);
            assert(std::abs(221.*(Truck.VX-950.)+120.*(Car.VX-Before.VX))<1.e-6);
            assert(std::abs(221.*Truck.VY+120.*(Car.VY-Before.VY))<1.e-6);
        }
    }
    const auto Truck=Drive::Van(3.4),Car=Drive::Patrol(3.4);
    assert(Same(Truck,Drive::Van(10000.)) && Same(Car,Drive::Patrol(10000.)));
    assert(Truck.X>1000. && Truck.X<1200. && Car.X-Drive::Patrol(0.).X>1000. && Car.X<1000.);
}

void Passage(const std::vector<Point>& Body)
{
    const auto Truck=Road::Fit(Drive::Van(3.4)),Car=Road::Fit(Drive::Patrol(3.4));
    const Basis A(Truck),B(Car);
    double Rightmost=-10000.,Rear=10000.,Pass=10000.,Clear=10000.;
    for (const auto& V:Body) Rightmost=std::max(Rightmost,B.Place(V).Y);
    // Обе створки от закрытого положения до упора. В рабочем положении
    // проверяем проходы с каждой стороны оси между створками и поперёк за ними.
    for (int Side:{-1,1})
    {
        const auto Door=Van::Door(Side);
        for (int Deg=0;Deg<=98;++Deg)
        {
            const Basis Hinge({-215.,76.*Side,0.,-Side*double(Deg)});
            for (const auto& V:Door.Vertices)
            {
                const auto& P=V.Position;
                const auto Q=Hinge.Place({P[0],P[1],P[2]});
                Clear=std::min(Clear,A.Place(Q).Y-Rightmost);
                Rear=std::min(Rear,Q.X);
                if (Deg==98) Pass=std::min(Pass,Side*Q.Y);
            }
        }
    }
    std::fprintf(stderr,"Open doors %.2f cm each side, rear %.2f cm, patrol clearance %.2f cm\n",Pass,Rear,Clear);
    assert(Pass>60. && Rear>-300. && Clear>120.);
    assert(Truck.Y+114.+60.<370. && Truck.Y-98.>Rightmost+80.);
}

double Step(Vehicle P,Vehicle V,double Radius,int Hz)
{
    const double DX=V.X-P.X,DY=V.Y-P.Y;
    const double Yaw=(V.Yaw+P.Yaw)*.5*Rad;
    assert(DX>=-1.e-6 && std::hypot(DX,DY)<1210./Hz);
    const double WheelTravel=-(V.Spin-P.Spin)*Rad*Radius;
    assert(std::abs(DX*std::cos(Yaw)+DY*std::sin(Yaw)-WheelTravel)<.04);
    assert(std::abs(P.Roll-V.Roll)<27./Hz && std::abs(P.Pitch-V.Pitch)<12./Hz);
    return std::hypot(DX,DY)*Hz/100.;
}
void Report(Vehicle V,double Speed)
{
    const auto F=Road::Fit(V);
    std::printf(",%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f",
        F.X,F.Y,F.Z,F.Yaw,F.Pitch,F.Roll,F.Spin,F.Steer,Speed);
}

void Frames(int Hz,const std::vector<Point>& Body)
{
    PosadkaChapters::Reading Book;
    Book.Page=92;
    PosadkaClash::Take Scene;
    Scene.Begin(Book,false);
    auto P=Drive::Van(Drive::Begin),Q=Drive::Patrol(Drive::Begin);
    double Left=0.,Right=0.,Peak=0.,Low=0.,Drop=0.;
    bool Brace=false,Pass=false;
    for (int Tick=0;Tick<=Hz*10;++Tick)
    {
        if (Tick) Scene.Advance(1./Hz,false);
        const double Age=Scene.ImpactAge();
        assert(std::abs(Age-(double(Tick)/Hz-5.25))<1.e-8);
        Brace|=Scene.Game.Now==Phase::Brace;
        Pass|=Scene.Game.Now==Phase::Pass;
        const auto A=Drive::Van(Age),B=Drive::Patrol(Age);
        const double SpeedA=Tick ? Step(P,A,37.,Hz):9.5,SpeedB=Tick ? Step(Q,B,28.08,Hz):9.05;
        if (Scene.Transfer()) assert(Same(A,Drive::Van(3.4)) && Same(B,Drive::Patrol(3.4)));
        assert(Same(Stage::Position(Scene,Stage::Coach),Road::Fit(A)));
        assert(Same(Stage::Position(Scene,Stage::Patrol),Road::Fit(B)));
        for (int J=0;J<4;++J)
        {
            for (bool Police:{false,true})
            {
                const auto& V=Police ? B:A;
                const auto W=Stage::Position(Scene,(Police ? Stage::Patrol+1:Stage::Tyre)+J);
                assert(W.Pitch==V.Spin && W.Yaw==V.Yaw+(J<2 ? V.Steer:0.));
                const double Z=Road::Height(W.X,W.Y);
                assert(std::abs(W.Z-Z-(Police ? 28.08:37.))<1.e-6);
                assert(std::abs(W.Y)<340.);
                Drop=std::max(Drop,Road::Fit({W.X,W.Y}).Z-Z);
            }
        }
        const Basis VanFrame(Road::Fit(A)),CarFrame(Road::Fit(B));
        for (const auto& V:Body)
        {
            const Point W=CarFrame.Place(V);
            Left=std::min(Left,W.Y);
            assert(W.X>=-6000. && W.X<=2100.);
            if (Age<-.24 || Age>.44) assert(VanFrame.Local(W).Y<-114.);
        }
        for (double X:{-225.,225.}) for (double Z:{0.,286.})
            Right=std::max(Right,VanFrame.Place({X,114.,Z}).Y);
        Peak=std::max(Peak,A.Roll);
        Low=std::min(Low,A.Roll);
        std::printf("%d,%d,%.7f",Hz,Tick,Age);
        Report(A,SpeedA);Report(B,SpeedB);std::putchar('\n');
        P=A;Q=B;
    }
    std::fprintf(stderr,"%d Hz road envelope %.2f..%.2f cm, van roll %.2f..%.2f deg, tyre drop %.2f cm\n",Hz,Left,Right,Low,Peak,Drop);
    assert(Drop>4.5 && Drop<6.);
    assert(Brace && Pass && Scene.Transfer() && Peak>3.6 && Low<-1.9 && Left>=-340. && Right<=340.);
}
}

int main(int Argc,char** Argv)
{
    const auto Body=Read(Argc>1 ? Argv[1]:"Content/PosadkaData");
    Contact(Body);
    Dynamics();
    Passage(Body);
    std::puts("hz,frame,age_s,van_x_cm,van_y_cm,van_z_cm,van_yaw_deg,van_pitch_deg,van_roll_deg,van_spin_deg,"
              "van_steer_deg,van_mps,dps_x_cm,dps_y_cm,dps_z_cm,dps_yaw_deg,dps_pitch_deg,dps_roll_deg,"
              "dps_spin_deg,dps_steer_deg,dps_mps");
    for (int Hz:{30,60,120}) Frames(Hz,Body);
}
