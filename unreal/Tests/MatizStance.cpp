// node tools/test/unreal-style.mjs ./MatizStance [unreal/Content/PosadkaData каталог_кадров]
#include "ReadCatalog.h"
#include "../Source/Posadka35/PosadkaFleetFit.h"
#include "../Source/Posadka35/PosadkaFleetWheels.h"
#include "../Source/Posadka35/PosadkaRide.h"
#include "../Source/Posadka35/PosadkaRidePanel.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>

namespace
{
using namespace PosadkaStance;
constexpr int Model=PosadkaLineup::Matiz;

void Check(const FleetFit& Fitment,PosadkaStyle::Catalog& C)
{
    const auto Original=C.Installed;
    int Builds=0;
    for (int Rim=0; Rim<23; ++Rim) for (int Tyre=0; Tyre<11; ++Tyre)
    for (int Size=0; Size<4; ++Size) for (int Tilt=0; Tilt<=20; ++Tilt)
    {
        for (bool Rear:{false,true})
        {
            C.Installed.at(PosadkaStyle::WheelKey("rims",Rear))=Rim;
            C.Installed.at(PosadkaStyle::WheelKey("tyre",Rear))=Tyre;
            C.Installed.at(PosadkaStyle::WheelKey("rimSize",Rear))=Size;
        }
        for (int Mask=0;Mask<4;++Mask)
        {
            C.Installed.at("fbumper")=Mask&1 ? PosadkaMatiz::TurboFront : 0;
            C.Installed.at("rbumper")=Mask&2 ? PosadkaMatiz::TurboRear : 0;
            Setup S{{135,-3,20,0,Tilt,20-Tilt}};
            const auto Before=Fitment.Guide(S,C);
            assert(Before.Align(S));
            assert(S.Valid() && S.Value[0]==135 && S.Value[1]==-3 && S.Value[4]==Tilt && S.Value[5]==20-Tilt);
            const auto After=Fitment.Guide(S,C);
            const Setup Fitted=S;
            assert(After.Align(S) && S==Fitted);
            for (int A=0;A<2;++A)
            {
                const auto& Row=After.Axle[A];
                assert(Row.Target==S.Value[2+A]);
                assert(Row.Inset>=3 || Row.Target==0);
                assert(Row.Inset<=7 || Row.Target==20);
                assert(std::abs(Before.Axle[A].Offset+Before.Axle[A].Inset-Row.Offset-Row.Inset)<=2);
            }
            ++Builds;
        }
    }
    C.Installed=Original;
    std::cout<<"M150: "<<Builds<<" axle combinations, independent spacing and camber OK\n";
}

void Review(const std::filesystem::path& Output,const FleetFit& Body,PosadkaStyle::FleetWheels& Wheels)
{
    std::filesystem::create_directories(Output);
    auto& C=Wheels.Menu;
    C.Focus(C.SectionOf("kit"));
    C.Pick(4);
    C.Do(PosadkaStyle::Action::Apply);
    C.Close();
    for (bool Rear:{false,true})
    {
        C.Installed.at(PosadkaStyle::WheelKey("rims",Rear))=21;
        C.Installed.at(PosadkaStyle::WheelKey("tyre",Rear))=2;
    }
    std::ofstream Kit(Output/"wheels.txt");
    for (int K=0;K<4;++K)
    {
        Kit<<C.Lateral(K,true)-C.Lateral(K,false);
        for (auto* Key:{"rims","tyre","disc","caliper"})
            Kit<<" "<<Wheels.Mesh(*C.Find(Key),K);
        Kit<<"\n";
    }
    Editor E;
    E.Open(C,Model);
    E.Focus=2;
    E.Draft.Value={127,0,0,0,6,8};
    const auto Guide=Body.Guide(E.Draft,C);
    assert(Guide.Align(E.Draft));
    const auto At=Body.Guide(E.Draft,C);
    for (const auto& M:At.Axle) std::cout<<"Offset "<<M.Offset<<" mm, inset "<<M.Inset<<" mm\n";
    Motion Ride;
    std::ofstream Trace(Output/"views.txt"),Hud(Output/"panel.tsv");
    Trace<<std::setprecision(12);
    const auto Pose=[&](int I,PosadkaOrbit::Vec Eye,PosadkaOrbit::Vec Target,double Fov)
    {
        Ride.Step(Body,C,E.Visible(C),0.,E.Steer,true);
        PosadkaDrive::State Driving;
        Ride.ConfigureFleet(Driving);
        assert(Driving.TrackFront==Ride.Side(1) && Driving.TrackRear==Ride.Side(3));
        assert(Driving.CamberFront==Ride.Applied.Camber(false) && Driving.CamberRear==Ride.Applied.Camber(true));
        Trace<<I;
        for (auto V:{Eye,Target}) Trace<<" "<<V.X<<" "<<V.Y<<" "<<V.Z;
        Trace<<" "<<Fov<<" "<<Ride.Drop<<" "<<Ride.Applied.Pitch();
        for (int K=0;K<4;++K)
            Trace<<" "<<Ride.Side(K)<<" "<<Ride.Lift[K]<<" "<<Ride.Camber(K)<<" "<<Ride.Angle(K);
        Trace<<"\n";
    };
    E.Comparing=true;
    Pose(0,{417,333,155},{5,0,64},50);
    E.Comparing=false;
    Pose(1,{417,333,155},{5,0,64},50);
    Pose(2,{-408,-351,132},{-8,0,61},50);
    Pose(3,{293,163,55},{148,26,38},46);
    E.Steer=1;
    PosadkaOrbit::Camera Camera;
    Camera.Reset();
    Camera.ShowCard(true,E.PanelShift);
    Camera.Look(E.View(C));
    const auto Frame=Camera.Tick(2.,16./9.,true);
    Pose(4,Frame.Eye,Frame.Target,Frame.Fov);
    const auto Live=Body.Guide(E.Draft,C,Ride.Drop,Ride.Applied.Pitch());
    assert(Live.Clearance==int(std::lround(106.-10.*Ride.Drop)));
    Panel{1280,720,-1,-1,Live}.Draw(E.Draft,E.Focus,E.Steer,false,Ride.Clearance(),
        [&](float X,float Y,float W,float H,unsigned Color,float Alpha)
        { Hud<<"box\t"<<X<<'\t'<<Y<<'\t'<<W<<'\t'<<H<<'\t'<<Color<<'\t'<<Alpha<<'\n'; },
        [&](const std::string& Name,float X,float Y,float Size,unsigned Color,float W,bool Center)
        { Hud<<"text\t"<<Name<<'\t'<<X<<'\t'<<Y<<'\t'<<Size<<'\t'<<Color<<'\t'<<W<<'\t'<<Center<<'\n'; },
        170.-10.*Ride.Limit);
    assert(Kit && Trace && Hud);
}
}

int main(int Argc,char** Argv)
{
    PosadkaStickers::Editor Stamps;
    const auto Source=PosadkaFixture::Read(Stamps);
    std::ifstream Data("unreal/Content/PosadkaData/runtime/stance.bin",std::ios::binary);
    const std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(Data),{});
    Fit Map;
    assert(Map.Load(Bytes));
    const auto Center=[](int K)
    {
        const auto Hub=PosadkaLineup::Hub(K,Model);
        return PosadkaOrbit::Vec{Hub.Y,Hub.Z,Hub.X}*.01;
    };
    PosadkaStyle::FleetWheels Wheels;
    assert(Wheels.Init(Source,PosadkaLineup::Cars[Model].Base,Center(1),Center(3),false,true));
    const FleetFit Body{Model,&Map};
    Check(Body,Wheels.Menu);
    if (Argc==2) Review(Argv[1],Body,Wheels);
}
