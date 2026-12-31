// №53. Реальные каталог, профили колёс и ограничитель арок ВАЗ-2114.
// node ../tools/test/unreal-style.mjs ./BankYardLift Content/PosadkaData Content/PosadkaData/runtime/stance.bin
#include "ReadCatalog.h"
#include "../Source/Posadka35/PosadkaBankYard.h"
#include "../Source/Posadka35/PosadkaRide.h"
#include "../Source/Posadka35/PosadkaFleetFit.h"
#include "../Source/Posadka35/PosadkaFleetWheels.h"
#include <cstdio>
#include <fstream>
#include <iterator>

namespace
{
namespace Y=PosadkaBankYard;
using namespace PosadkaStance;
constexpr int Car=PosadkaLineup::Torp;
using Fleet=PosadkaStyle::FleetWheels;
using Catalog=PosadkaStyle::Catalog;

auto Wheels(const Catalog& Menu)
{
    std::array<std::string,8> Meshes;
    for (int I=0;I<4;++I)
    {
        Meshes[2*I]=Menu.WheelMesh(*Menu.Find("rims"),I);
        Meshes[2*I+1]=Menu.WheelMesh(*Menu.Find("tyre"),I);
    }
    return Meshes;
}

void Check(const FleetFit& Solver,const Fleet& Profile,int Hz,int Model)
{
    const auto& C=Profile.Menu;
    const auto Saved=C.Ride;
    const auto Before=Profile.Encode();
    const auto Parts=C.Installed;
    const auto Draft=C.Draft;
    const auto Rims=Wheels(C);
    const bool Stock=Saved.Value[0]==170;
    assert(Saved.Valid() && C.Visible()==Parts && Y::Temporary(Saved,false)==Saved);
    assert(Solver.FactoryTyre(C,false)==(Model==0));
    const double Dt=1./Hz;
    PosadkaDrive::State Drive;
    Drive.Spec=PosadkaLineup::Cars[Car].Spec;
    Drive.Yaw=Y::Road::RepairYaw;
    Drive.Vx=3.*std::cos(Drive.Yaw);
    Drive.Vy=3.*std::sin(Drive.Yaw);
    const auto Frame=[&](double Station,double Height)
    {
        return Y::Frame{Y::Offset(Y::Road::Repair,Drive.Yaw,Station),
            std::cos(Drive.Yaw),std::sin(Drive.Yaw),10.8,Height,true};
    };
    Motion Ride;
    Ride.Step(Solver,C,Saved,0.,0,false,&Drive);
    const Motion Parked=Ride;
    const double Initial=Ride.Clearance();
    assert(Stock ? Initial==170. : Initial<Y::Minimum);
    // Не подменяем фактическую высоту ползунком. За один кадр заниженный
    // кузов не успевает подняться и проезд через край должен быть отклонён.
    Y::Crossing Late;
    auto Trial=Ride;
    assert(!Late.Drive(Frame(-4.-Dt,Initial),Dt,true));
    Trial.Step(Solver,C,Y::Temporary(C.Ride,true),Dt,0,false,&Drive);
    assert(!Late.Drive(Frame(-4.+2.*Dt,Trial.Clearance()),Dt,true));
    assert(Late.Retry==(Stock ? Y::Miss::None:Y::Miss::Low));
    double MaxUp=0.,MaxDown=0.,Entered=0.;
    int Meets=Stock ? 0:-1,Returned=Stock ? 0:-1;
    const auto Step=[&](bool Up)
    {
        const auto Wanted=Y::Temporary(C.Ride,Up);
        assert(C.Ride==Saved && Wanted.Value[0]==(Up ? 170:Saved.Value[0]));
        const double Last=Ride.Clearance();
        Ride.Step(Solver,C,Wanted,Dt,0,false,&Drive);
        assert(Ride.Applied==Wanted && Ride.Drop<=Ride.Limit+1.e-8);
        for (int I=1;I<6;++I) assert(Ride.Applied.Value[I]==Saved.Value[I]);
        for (int I=0;I<4;++I)
        {
            assert(Ride.Side(I)==Parked.Side(I) && Ride.Camber(I)==Parked.Camber(I));
            assert(Ride.Lift[I]==Parked.Lift[I] && Ride.Angle(I)==Parked.Angle(I));
        }
        const double Now=Ride.Clearance(),Delta=Up ? Now-Last:Last-Now;
        // Пиковая производная критически затухающей пружины, плюс допуск
        // на округление при полном затухании.
        const double MaxStep=(170.-Initial)*(Up ? 9.:7.)*Dt/std::exp(1.);
        assert(Now>=Initial-1.e-6 && Now<=170.+1.e-6 && Delta>=-1.e-6 && Delta<=MaxStep+.001);
        if (Stock) assert(Now==170.);
        auto& Peak=Up ? MaxUp:MaxDown;
        Peak=std::max(Peak,Delta);
        return Now;
    };
    Y::Crossing Gate;
    bool Passed=false;
    for (int I=1;I<=4*Hz && !Passed;++I)
    {
        const double Height=Step(true);
        if (Height>=Y::Minimum && Meets<0) Meets=I;
        if (I==Hz) Entered=Height;
        Passed=Gate.Drive(Frame(-7.+3.*I*Dt,Height),Dt,true);
        assert(Gate.Retry==Y::Miss::None);
    }
    assert(Passed && Meets>=0 && Meets<Hz && Entered>=Y::Minimum && Ride.Clearance()==170.);
    for (int I=1;I<=3*Hz;++I)
    {
        const double Height=Step(false);
        if (Height-Initial<=.1 && Returned<0) Returned=I;
    }
    assert(Returned>=0 && Returned<=2*Hz && Ride.Clearance()==Initial);
    assert(Profile.Encode()==Before && C.Ride==Saved && C.Installed==Parts && C.Draft==Draft && Rims==Wheels(C));
    std::printf("%d,%d,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%d\n",
        Hz,Model,Saved.Value[0],Initial,Meets*Dt,Entered,MaxUp,MaxDown,Returned*Dt,
        Ride.Clearance(),int(Late.Retry==Y::Miss::Low));
}
}

int main(int argc,char** argv)
{
    if (argc!=2) return 2;
    std::ifstream In(argv[1],std::ios::binary);
    const std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(In),{});
    Fit Data;
    if (!In || !Data.Load(Bytes)) return 2;
    PosadkaStickers::Editor Decals;
    const auto Source=PosadkaFixture::Read(Decals);
    const auto Centre=[](int I)
    {
        const auto P=PosadkaLineup::Hub(I,Car);
        return PosadkaOrbit::Vec{P.Y,P.Z,P.X}*.01;
    };
    Fleet Profile;
    assert(Profile.Init(Source,PosadkaLineup::Cars[Car].Base,Centre(1),Centre(3),false,false,false,Fleet::BodyIndex(Car)));
    auto& Menu=Profile.Menu;
    const FleetFit Solver{Car,&Data};
    std::puts("hz,rim_option,slider_mm,initial_mm,reach_155_s,entry_mm,max_up_mm_frame,max_down_mm_frame,return_0_1mm_s,final_mm,late_rejected");
    for (const Setup& Ride:{Setup{},Setup{{100,0,0,0,0,0}},Setup{{61,2,7,9,12,15}}})
    {
        Menu.Ride=Ride;
        const int Option=Ride.Value[0]==61 ? 2:0;
        if (Option)
        {
            for (bool Rear:{false,true})
                Menu.Installed.at(PosadkaStyle::WheelKey("rims",Rear))=Option;
            Menu.Draft=Menu.Installed;
            const auto Before=Profile.Encode();
            Profile.Commit();
            assert(Profile.Encode()!=Before);
            for (const auto& Mesh:Wheels(Menu)) assert(!Data.WheelProfile(Mesh).empty());
        }
        for (int Hz:{30,60,120}) Check(Solver,Profile,Hz,Option);
    }
}
