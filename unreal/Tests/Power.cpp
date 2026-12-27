// Из корня проекта: c++ -std=c++20 -O2 unreal/Tests/Power.cpp -o power && ./power
#include "../Source/Posadka35/PosadkaDynamics.h"
#include <cassert>
#include <cstdio>
#include <iomanip>
#include <iostream>
#include <string_view>

using namespace PosadkaDrive;
namespace
{
constexpr Contact Ground[]={{1.275,-.699,0,true},{1.275,.699,0,true},
                            {-1.155,-.700,0,true},{-1.155,.700,0,true}};
const Road Flat(Ground,0,0);
constexpr Controls Gas{1,0,false}, Nos{1,0,false,true}, Stop{-1,0,false};

// Связь с tools/test/unreal-performance.mjs без парсинга текста исходников.
// Сначала каталог с названиями через табуляцию, затем по одной строке на опыт.
int Dump()
{
    std::cout<<std::setprecision(17);
    int I=0;
    for (const auto& P:PosadkaPerf::Parts)
    {
        std::cout<<P.Id<<'\t'<<PosadkaPerf::Name(I)<<'\t'<<P.Gain;
        for (int L=0; L<=3; ++L) std::cout<<'\t'<<PosadkaPerf::Stage(I,L);
        std::cout<<'\n';
        ++I;
    }
    I=0;
    for (const auto& H:PosadkaPerf::Sliders)
    {
        std::cout<<H.Id<<'\t'<<PosadkaPerf::Tuning(I)<<'\t'<<PosadkaPerf::Low(I)<<'\t'
                 <<PosadkaPerf::High(I)<<'\t'<<PosadkaPerf::Need(I)<<'\t'<<H.Mix<<'\n';
        ++I;
    }
    int Adjust=0;
    while (std::cin>>Adjust)
    {
        PosadkaPerf::Build E;
        for (int& L:E.Level) std::cin>>L;
        for (int& T:E.Tune) std::cin>>T;
        double Cf,Cr,Tf,Tr,Wing,Canards;
        if (!(std::cin>>Cf>>Cr>>Tf>>Tr>>Wing>>Canards) || !E.Valid()) return 2;
        if (Adjust) E.Adjust(0,E.Tune[0]);
        const Tuning M(E,Cf,Cr,Tf,Tr,Wing,Canards);
        for (int J=0; J<int(E.Tune.size()); ++J) std::cout<<E.Unlocked(J)<<' '<<E.H(J)<<' ';
        for (double D:{M.Engine,M.FinalDrive,M.ShiftTime,M.Grip,M.FrontGrip,M.RearGrip,
                       M.Traction,M.Differential,M.Lock,M.Launch,M.Control,M.Response,
                       M.Range,M.Stability,M.Counter,M.Breakaway,M.Brake,M.Abs,M.Bias,
                       M.Hand,M.Springs,M.Damping,M.Bar,M.Downforce,M.Drag,M.Nitrous,
                       M.Duration,M.Recharge})
            std::cout<<D<<' ';
        std::cout<<'\n';
    }
    return std::cin.eof() ? 0 : 2;
}

State Stage(int Level)
{
    State Car;
    Car.Equipment.Level.fill(Level);
    return Car;
}

void Run(State& Car,Controls Input,int Steps,const Road& Track=Flat)
{
    double Z=0;
    for (int N=0; N<Steps; ++N)
    {
        Car.Advance(Input,Track,Z);
        assert(Car.Rpm>=850 && Car.Rpm<=6500 && Car.Tank>=0 && Car.Tank<=1);
        assert(Car.Gear==-1 || (Car.Gear>=1 && Car.Gear<=5));
        assert(std::isfinite(Car.Slip+Car.Vx+Car.Vy+Car.Yaw+Car.BodyPitch+Car.BodyRoll));
    }
}

double StopDistance(State Car)
{
    Car.Vx=100./3.6;
    Car.Gear=4;
    double Distance=0;
    for (int I=0; I<1200 && Car.Vx>0; ++I)
    {
        const double Prior=Car.Vx;
        Run(Car,Stop,1);
        Distance+=.5*(Prior+std::max(0.,Car.Vx))*StepTime;
    }
    assert(Car.Vx==0 && Car.Braking);
    return Distance;
}

void Straight()
{
    double Previous=100, Top=0, Brake=100, Pause=10;
    for (int L=0; L<=3; ++L)
    {
        State Car=Stage(L);
        double Sprint=0, ShiftTime=0;
        int Shifts=0;
        for (int N=1; N<=7200; ++N)
        {
            const int Last=Car.Gear;
            Run(Car,Gas,1);
            if (Car.Gear!=Last)
            {
                assert(Car.Gear==Last+1 && Car.Shift>0);
                ++Shifts;
            }
            if (Car.Shift>0) ShiftTime+=StepTime;
            if (!Sprint && Car.Vx*3.6>=100) Sprint=N*StepTime;
        }
        const double Stop100=StopDistance(Stage(L));
        assert(Shifts==4 && Car.Gear==5 && ShiftTime<Pause);
        assert(Sprint>0 && Sprint<Previous && Car.Vx>Top && Stop100<Brake);
        Previous=Sprint;
        Brake=Stop100;
        Top=Car.Vx;
        Pause=ShiftTime;
        std::printf("L%d: 0-100 %.3f s, max %.1f km/h, 100-0 %.2f m, shifting %.3f s\n",
                    L,Sprint,Top*3.6,Stop100,Pause);
    }
    State Crash=Stage(3);
    Crash.Gear=5;
    Run(Crash,Gas,100);
    assert(Crash.Gear==1 && Crash.Vx>1);
}

void Bottle()
{
    auto Stock=Stage(0);
    Run(Stock,Nos,240);
    assert(Stock.Tank==1 && !Stock.Boost);
    auto Dry=Stage(3), Long=Dry, Strong=Dry;
    Long.Equipment.Adjust(16,-10);
    Strong.Equipment.Adjust(16,10);
    for (State* Car:{&Dry,&Long,&Strong})
    {
        Car->Vx=30;
        Car->Gear=3;
        Run(*Car,Car==&Dry ? Gas : Nos,180);
    }
    assert(Strong.Boost && Long.Boost && !Dry.Boost && Long.Tank>Strong.Tank);
    assert(Strong.Vx>Long.Vx && Long.Vx>Dry.Vx);
    std::printf("108 km/h + 1.5 s: dry %.1f, long %.1f, strong %.1f km/h\n",
                Dry.Vx*3.6,Long.Vx*3.6,Strong.Vx*3.6);
    Run(Strong,Nos,300);
    Run(Long,Nos,300);
    assert(!Strong.Boost && Strong.Tank==0 && Long.Boost);
    Run(Strong,Gas,120);
    assert(std::abs(Strong.Tank-1.45/28)<1.e-9);
    Run(Strong,Gas,2400);
    assert(Strong.Tank==1);
    Run(Strong,{1,0,true,true},1);
    assert(!Strong.Boost && Strong.Tank==1 && Strong.WheelSpeed(-1,0,0)==0);
    auto Reverse=Stage(3);
    Run(Reverse,{-1,0,false,true},360);
    assert(Reverse.Tank==1 && !Reverse.Boost && Reverse.Gear<0);
}

void Handling()
{
    for (int I=0; I<17; ++I)
    {
        auto A=Stage(2), B=A;
        A.Equipment.Adjust(I,-10);
        B.Equipment.Adjust(I,10);
        A.Vx=B.Vx=20;
        A.Gear=B.Gear=2;
        A.Pedal=B.Pedal=1;
        const bool Brake=I==5 || I==10 || I==11;
        const Controls Input{Brake ? -1. : 1.,.6,I==13,I==16};
        Run(A,Input,42);
        Run(B,Input,42);
        const double Delta=std::abs(A.Yaw-B.Yaw)+std::abs(A.Vx-B.Vx)+std::abs(A.Tank-B.Tank)+
                           std::abs(A.BodyPitch-B.BodyPitch)+std::abs(A.BodyRoll-B.BodyRoll);
        // Лаунч-контроль работает в зоне старта. Полный газ проверяем отдельно.
        if (I!=7) assert(Delta>1.e-7);
    }
    State Off, Launch;
    Off.Equipment.Adjust(7,-10);
    Launch.Equipment.Adjust(7,10);
    Run(Off,Gas,150);
    Run(Launch,Gas,150);
    assert(Launch.Vx>Off.Vx && Launch.Slip<Off.Slip && Off.Slip>0);
    assert(Off.WheelSpeed(-1,0,0)>Off.WheelSpeed(1,0,0));
    auto Open=Stage(2), Locked=Open;
    Open.Equipment.Adjust(8,-10);
    Locked.Equipment.Adjust(8,10);
    Road Split=Flat;
    Split.Rear=.5;
    Run(Open,Gas,180,Split);
    Run(Locked,Gas,180,Split);
    assert(Open.Vx<Locked.Vx);
    Open.YawRate=Locked.YawRate=1;
    assert(Open.WheelSpeed(-1,-.7,0)>Open.WheelSpeed(-1,.7,0));
    assert(Locked.WheelSpeed(-1,-.7,0)==Locked.WheelSpeed(-1,.7,0));

    auto Strong=Stage(3), Weak=Strong;
    Strong.Equipment.Adjust(10,10);
    Weak.Equipment.Adjust(10,-10);
    assert(StopDistance(Strong)<StopDistance(Weak));
    auto Low=Stage(1), High=Low;
    for (int I:{14,15})
    {
        Low.Equipment.Adjust(I,-10);
        High.Equipment.Adjust(I,10);
    }
    Low.Vx=High.Vx=18;
    Run(Low,{0,.6,false},72);
    Run(High,{0,.6,false},72);
    assert(std::abs(Low.BodyRoll)>std::abs(High.BodyRoll));
    for (int Sign:{-10,10})
    {
        auto Extreme=Stage(3);
        Extreme.Equipment.Tune.fill(Sign);
        Extreme.CamberFront=Extreme.CamberRear=.20;
        Extreme.TrackFront=Extreme.TrackRear=8.5;
        Extreme.Wing=.40;
        Extreme.Canards=.21;
        Extreme.Lowering=.12;
        for (int N=0; N<100; ++N)
            Run(Extreme,{N%7==0 ? -1. : 1.,N%2 ? 1. : -1.,N%9==0,N%3==0},90);
    }
}
}

int main(int Argc,char** Argv)
{
    if (Argc==2 && std::string_view(Argv[1])=="--dump") return Dump();
    if (Argc!=1) return 2;
    Straight();
    Bottle();
    Handling();
    std::puts("Power OK");
}
