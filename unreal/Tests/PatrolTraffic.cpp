// Из unreal: c++ -std=c++20 -O2 Tests/PatrolTraffic.cpp -o /tmp/pt && /tmp/pt
#include "../Source/Posadka35/PosadkaPursuit.h"
#include <cassert>
#include <iostream>
#include <numbers>

namespace
{
using namespace PosadkaTraffic;
constexpr Occupant Player{420.,0.,0.,0.,0.};

Flow Street()
{
    Flow F;
    F.Roads.push_back({{{0,0,14,0},{1000,0,14,1000}},{},1000,false});
    auto& A=F.Slots[0];
    A.Path=0;
    A.S=384.;
    A.Car=F.Roads[0].Sample(A.S,1);
    A.Car.Speed=13.;
    return F;
}

void Queue(int Hz,double Wet,bool Skid)
{
    auto F=Street();
    PosadkaPursuit::Chase C;
    C.SetStars(1);
    auto& Unit=C.Units[0];
    Unit.Path=0;
    Unit.S=414.7;
    Unit.Car=F.Roads[0].Sample(Unit.S,6);
    auto& Civil=F.Slots[0].Car;
    if(Skid)
    {
        Civil.Wreck=true;
        Civil.X=404.;
        Civil.SlideX=16.;
    }
    for(int N=0;N<6*Hz;++N)
    {
        // Порядок UpdateTraffic: снимок до движения, затем шаг погони.
        const Occupant Cars[]={Body(Unit.Car)};
        F.Advance(1./Hz,Player,nullptr,Wet,Cars);
        C.Advance(1./Hz,F,Player,nullptr,false,Wet);
        assert(Unit.Active() && F.Slots[0].Active());
        assert(!Touch(Civil,Body(Unit.Car)) && Unit.Car.X==414.7);
    }
    assert(Civil.Brake && Civil.Speed==0.);
    const double Gap=Unit.Car.X-Civil.X;
    if(Skid) assert(Gap>=4.68 && Gap<4.94);
    else assert(std::abs(Gap-6.25)<.001);
    std::cout<<(Skid ? " skid " : " queue ")<<Gap<<" m";
}

void CrossAndClear(int Hz,double Wet)
{
    // Поперечный кузов задевает край полосы, хотя его центр вне коридора Follow.
    auto F=Street();
    const Occupant Across[]={{404.,2.8,std::numbers::pi/2.,0.,0.}};
    const auto& Civil=F.Slots[0].Car;
    for(int I=0;I<4*Hz;++I)
    {
        F.Advance(1./Hz,Player,nullptr,Wet,Across);
        assert(!Touch(Civil,Across[0]));
    }
    assert(Civil.Brake && Civil.X>400. && Civil.X<404.);
    // Уже пересекающиеся защитные контуры должны свободно расходиться.
    const Occupant Behind[]={{Civil.X-4.,0.,0.,0.,0.}};
    assert(Touch(Civil,Behind[0]));
    for(int I=0;I<Hz;++I) F.Advance(1./Hz,Player,nullptr,Wet,Behind);
    assert(!Touch(Civil,Behind[0]) && Civil.Speed>1.);
}

void Spawn()
{
    auto F=Street();
    F.Slots.fill({});
    F.Sites={{0,590.,590.,0.}};
    const Occupant Parked[]={{590.,0.,0.,0.,0.}};
    for(int I=0;I<30;++I) F.Advance(Flow::Tick,Player,nullptr,0.,Parked);
    assert(!F.Slots[0].Active());
    for(int I=0;I<30;++I) F.Advance(Flow::Tick,Player,nullptr,0.);
    assert(F.Slots[0].Active());
}
}

int main()
{
    Spawn();
    for(double Wet:{0.,1.}) for(int Hz:{30,60,120})
    {
        std::cout<<Hz<<" Hz wet="<<Wet;
        Queue(Hz,Wet,false);
        Queue(Hz,Wet,true);
        CrossAndClear(Hz,Wet);
        std::cout<<" OK\n";
    }
}
