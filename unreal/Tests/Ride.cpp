// Воспроизводим решения подвески и траектории камеры UE на данных проектного каталога.
// Через unreal-style.mjs --layers <сборка> <профили> [сценарий]. В сценарии одна строка на кадр:
// длительность с предыдущего в секундах, шесть ползунков, активный ряд, выворот, сравнение.
#include "ReadCatalog.h"
#include "../Source/Posadka35/PosadkaRideTour.h"
#include "../Source/Posadka35/PosadkaFleetFit.h"
#include "../Source/Posadka35/PosadkaFleetWheels.h"
#include <fstream>
#include <iterator>
#include <iomanip>

using namespace PosadkaStance;

static void Test(const Fit& F,PosadkaStyle::Catalog C)
{
    Editor E;
    E.Open(C);
    const auto Saved=C.Ride;
    E.Draft.Value={56,3,7,9,13,9};
    E.Comparing=true;
    assert(E.Visible(C)==Saved && !E.Close(C,true) && !E.Active);
    E.Open(C);
    E.Draft.Value={61,2,7,11,15,13};
    assert(E.Close(C,true) && C.Ride.Value[0]==61);
    E.Open(C);
    E.Draft={};
    assert(!E.Close(C,false) && C.Ride.Value[0]==61);
    for (int Hz : {12,24,30,60,120,144})
    {
        auto Demo=C;
        Demo.Ride={};
        E.Open(Demo);
        Tour Replay;
        Replay.Running=true;
        std::string Events;
        int Changes=0,Plan=E.Plan(),End=0;
        for (int I=0; I<Hz*19; ++I)
        {
            const bool Done=Replay.Advance(E,1./Hz,[&](int Id,double Gain)
            {
                assert(Gain>0 && Gain<=1);
                Events+=char('0'+Id);
            });
            if (E.Plan()!=Plan) { ++Changes; Plan=E.Plan(); }
            if (E.Comparing) assert(E.Visible(Demo)==Demo.Ride);
            assert(E.Visible(Demo).Valid());
            if (Done) { assert(E.Close(Demo,true)); ++End; }
        }
        assert(Events=="31111111432" && !Replay.Running && End==1 && Changes==4);
        assert((Demo.Ride==Setup{{61,0,7,10,12,15}}));
    }
    std::cout<<"StanceTour OK, 12–144 Hz, audio, camera changes and apply\n";
    const PosadkaOrbit::Vec P{171,-70,82};
    for (int Rate : {24,30,60,120,144})
    {
        Motion M;
        M.Step(F,C,Saved,0.);
        const double Initial=M.Drop;
        for (int I=0; I<Rate*3; ++I)
        {
            M.Step(F,C,C.Ride,1./Rate);
            assert(M.Drop<=M.Limit+.00001 && M.Applied.Valid());
            assert((M.Body(M.Body(P),true)-P).Length()<1.e-8);
        }
        const double Low=M.Drop;
        assert(std::abs(Low-F.Solve(C.Ride,C,0,0).Drop)<.01 && Low>Initial+1.);
        for (int Turn : {1,-1,0})
        {
            for (int I=0; I<Rate*2; ++I)
            {
                M.Step(F,C,C.Ride,1./Rate,Turn);
                assert(M.Drop<=M.Limit+.00001);
                assert(M.Side(0)==-M.Side(1) && M.Camber(2)==-M.Camber(3));
            }
            if (Turn)
            {
                assert(M.Left*Turn>0 && M.Right*Turn>0 && M.Right>M.Left);
                assert(M.Drop<=Low+.01);
            }
        }
        assert(std::abs(M.Drop-Low)<.01);
    }
    std::cout<<"Ride OK, 24–144 Hz, Ackermann, body transform, apply, compare and cancel\n";
}

template<class Resolver>
static int Trace(std::istream& File,const Resolver& F,PosadkaStyle::Catalog& C,int Version=0)
{
    Editor E;
    Motion M;
    PosadkaOrbit::Camera Camera;
    Camera.Reset();
    if (!Version) Camera.Look(PosadkaOrbit::WrapView(0,PosadkaOrbit::Overview));
    Camera.Tick(2.);
    E.Open(C,Version);
    M.Step(F,C,C.Ride,0.);
    std::cout<<std::setprecision(10);
    int Previous=-1;
    double Time=0;
    std::string Line;
    while (std::getline(File,Line))
    {
        if (Line.empty() || Line.front()=='#') continue;
        std::istringstream In(Line);
        double Dt;
        In>>Dt;
        for (auto& I:E.Draft.Value) In>>I;
        if (!(In>>E.Focus>>E.Steer>>E.Comparing) || !E.Draft.Valid() || Dt<0 || Dt>10 ||
            E.Focus<0 || E.Focus>5 || E.Steer<-1 || E.Steer>1) return 3;
        E.Follow=!Version && (E.Focus>=2 || E.Steer!=0);
        int Follow=0;
        if (In>>Follow)
        {
            if (Follow!=0 && Follow!=1) return 3;
            E.Follow=Follow!=0;
        }
        if (E.Plan()!=Previous) { Camera.ShowCard(true,E.PanelShift); Camera.Look(E.View(C)); Previous=E.Plan(); }
        const int Steps=std::max(1,int(std::lround(Dt*60)));
        PosadkaOrbit::Shot Shot;
        for (int I=0; I<Steps; ++I)
        {
            M.Step(F,C,E.Visible(C),Dt/Steps,E.Steer);
            Shot=Camera.Tick(Dt/Steps,16./9.,true);
        }
        Time+=Dt;
        std::cout<<Time;
        for (auto V:{Shot.Eye,Shot.Target}) std::cout<<" "<<V.X<<" "<<V.Y<<" "<<V.Z;
        std::cout<<" "<<Shot.Fov<<" "<<M.Drop<<" "<<M.Applied.Pitch();
        for (int I=0;I<4;++I) std::cout<<" "<<M.Side(I)<<" "<<M.Lift[I]<<" "<<M.Camber(I)<<" "<<M.Angle(I);
        std::cout<<"\n";
    }
    return File.eof() ? 0 : 4;
}

int main(int Argc,char** Argv)
{
    PosadkaStickers::Editor Stickers;
    auto C=PosadkaFixture::Read(Stickers);
    // Для новых кузовов используем штатные размеры колёс из PosadkaLineup,
    // для остальных читаем положения правых ступиц из world.json.
    if (Argc==12 && std::string(Argv[1])=="--layers" && std::string(Argv[2])=="--fleet")
    {
        const int Id=std::stoi(Argv[4]);
        if (Id<=0 || Id>=PosadkaLineup::Count) return 2;
        std::ifstream Source(Argv[3],std::ios::binary), Rows(Argv[11]);
        const std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(Source),{});
        Fit F;
        if (!F.Load(Bytes) || !Rows) return 2;
        const int Base=PosadkaLineup::Cars[Id].Base;
        std::istringstream Axles(Argv[4+Base]);
        PosadkaFleet::Point Hubs[2]{};
        for (auto& P:Hubs) if (!(Axles>>P.X>>P.Y>>P.Z)) return 2;
        const auto Centre=[&](int Axle)
        {
            auto P=Hubs[Axle];
            if (Id==5 || Id==PosadkaLineup::Matiz || PosadkaLineup::Offroad(Id)) P=PosadkaLineup::Hub(Axle*2+1,Id);
            return PosadkaOrbit::Vec{P.Y*.01,P.Z*.01,P.X*.01};
        };
        PosadkaStyle::FleetWheels Fleet;
        if (!Fleet.Init(C,Base,Centre(0),Centre(1),false,Id==PosadkaLineup::Matiz)) return 2;
        return Trace(Rows,FleetFit{Id,&F},Fleet.Menu,Id);
    }
    if ((Argc!=4 && Argc!=5) || std::string(Argv[1])!="--layers") return 1;
    std::ifstream Save(Argv[2],std::ios::binary), In(Argv[3],std::ios::binary);
    const std::string Build(std::istreambuf_iterator<char>(Save),{});
    const std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(In),{});
    Fit F;
    if (!PosadkaGarageSave::Restore(Build,C,Stickers) || !F.Load(Bytes)) return 2;
    if (Argc==4) { Test(F,C); return 0; }
    if (std::string(Argv[4])=="--tour")
    {
        std::stringstream Rows;
        Rows<<std::setprecision(17);
        Editor E;
        E.Open(C);
        for (int I=0; I<Tour::Frames; ++I)
        {
            Tour::Pose(E,I);
            Rows<<(I ? 1./24 : 1.);
            for (int V:E.Draft.Value) Rows<<' '<<V;
            Rows<<' '<<E.Focus<<' '<<E.Steer<<' '<<E.Comparing<<'\n';
        }
        return Trace(Rows,F,C);
    }
    std::ifstream File(Argv[4]);
    return Trace(File,F,C);
}
