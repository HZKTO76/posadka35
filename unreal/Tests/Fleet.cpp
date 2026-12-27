// c++ -std=c++20 -O2 unreal/Tests/Fleet.cpp -o Fleet
// node tools/test/unreal-fleet.mjs ./Fleet
#include "../Source/Posadka35/PosadkaFleet.h"
#include <cassert>
#include <iomanip>
#include <iostream>
#include <string_view>

using namespace PosadkaDrive;
namespace
{
constexpr Controls Gas{1}, Stop{-1};
struct Result { double Sprint=0, Top=0, Brake=0; };

Result Straight(State Car,const Road& Flat,bool Wet)
{
    Car.SetRoadWetness(Wet ? 1. : 0.,true);
    Result R;
    double Z=0.;
    for (int I=1;I<=7200;++I)
    {
        Car.Advance(Gas,Flat,Z);
        assert(Car.Vy==0 && Car.Rpm>=850 && Car.Rpm<=6500 && Car.Vx>0);
        if (R.Sprint==0 && Car.Vx*3.6>=100) R.Sprint=I*StepTime;
    }
    R.Top=Car.Vx*3.6;
    assert(R.Sprint>0 && Car.Gear==5 && Car.Vx<=Car.Spec.MaxSpeed && Car.Vx>.87*Car.Spec.MaxSpeed);
    Car.Vx=100./3.6;
    for (int I=0;Car.Vx>0 && I<1200;++I)
    {
        const double U=Car.Vx;
        Car.Advance(Stop,Flat,Z);
        R.Brake+=.5*(U+Car.Vx)*StepTime;
        assert(Car.Braking && Car.Vx<U);
    }
    assert(Car.Vx==0 && R.Brake>30 && R.Brake<70);
    return R;
}

void Axles(const State& Stock,const Road& Flat,const Contact (&W)[4])
{
    const bool Front=Stock.Spec.FrontDrive;
    double Z=0;
    for (bool Air:{false,true})
    {
        auto Car=Stock;
        auto Ground=Flat;
        (Air ? Ground.Front : Ground.Rear)=0;
        for (int K=0;K<120;++K) Car.Advance(Gas,Ground,Z);
        assert(Air==Front ? Car.Vx==0 : Car.Vx>2);
        assert(Car.Slip>0);
        const double F=Car.HubSpeed(W[0],W[0].Y,0), R=Car.HubSpeed(W[2],W[2].Y,0);
        assert(Front ? F>R : R>F);
    }
    State Hand=Stock, Reverse=Stock, Left=Stock, Right=Stock;
    Hand.Vx=Left.Vx=Right.Vx=16;
    for (int K=0;K<120;++K)
    {
        Hand.Advance({1,0,true},Flat,Z);
        assert(Hand.HubSpeed(W[2],W[2].Y,0)==0 && Hand.HubSpeed(W[0],W[0].Y,0)>0);
        Reverse.Advance(Stop,Flat,Z);
        Left.Advance({.7,-.45},Flat,Z);
        Right.Advance({.7,.45},Flat,Z);
    }
    assert(Reverse.Gear==-1 && Reverse.Vx< -2.);
    assert(Left.Yaw<0 && Right.Yaw>0 && std::abs(Left.Yaw+Right.Yaw)<1.e-10);
    assert(Front ? Hand.Slip>0 : Hand.Slip==0);
    auto Park=Stock;
    Park.Steer=.54;
    const double TurnRadius=Park.Spec.Base/std::tan(Park.Steer);
    for (int I=0;I<2;++I)
        assert(std::abs(Park.WheelAngle(W[I].Y)-std::atan2(W[I].X-W[I+2].X,TurnRadius-W[I].Y))<1.e-10);
}
}

int main(int Argc,char** Argv)
{
    const bool Dump=Argc==2 && std::string_view(Argv[1])=="--dump";
    if (!Dump && Argc!=1) return 2;
    std::cout<<std::setprecision(Dump ? 17 : 5);
    for (int I=0;I<int(Fleet.size());++I)
    {
        State Car;
        assert(ConfigureStock(Car,I));
        const auto& S=Car.Spec;
        assert(!ConfigureStock(Car,-1) && !ConfigureStock(Car,int(Fleet.size())) && S.Type==Fleet[I].Type);
        Contact W[4]{};
        for (int K=0;K<4;++K)
        {
            W[K]={(K<2 ? .5 : -.5)*S.Base+.06,K%2 ? .70 : -.70,0,true};
            if (Dump && !(std::cin>>W[K].X>>W[K].Y)) return 2;
        }
        const Road Flat(W,0,0);
        Axles(Car,Flat,W);
        const auto Dry=Straight(Car,Flat,false), Wet=Straight(Car,Flat,true);
        assert(Wet.Sprint>Dry.Sprint && Wet.Brake>Dry.Brake);
        if (!I) assert(Dry.Sprint==828*StepTime && std::abs(Dry.Brake-42.093756651)<1.e-7);
        if (Dump)
        {
            Car.Steer=.54;
            std::cout<<S.Type<<' '<<S.Kg<<' '<<S.Hp<<' '<<S.Scale<<' '<<S.Base<<' '<<S.WheelRadius<<' '
                     <<S.MaxSpeed<<' '<<S.Grip<<' '<<S.FrontDrive<<' '<<Dry.Sprint<<' '<<Dry.Top<<' '<<Dry.Brake<<' '
                     <<Car.WheelAngle(W[0].Y)<<' '<<Car.WheelAngle(W[1].Y)<<'\n';
        }
        else std::cout<<S.Type<<": 0-100 "<<Dry.Sprint<<" s, max "<<Dry.Top<<" km/h, 100-0 "<<Dry.Brake<<" m\n";
    }
}
