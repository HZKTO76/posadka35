// c++ -std=c++20 -O2 unreal/Tests/Pursuit.cpp -o /tmp/pursuit && /tmp/pursuit
#include "../Source/Posadka35/PosadkaPursuit.h"
#include "../Source/Posadka35/PosadkaPair.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

namespace
{
using namespace PosadkaPursuit;
using PosadkaTraffic::Body;
constexpr double Pi=3.141592653589793;
Flow Street()
{
    Flow F;
    F.Roads.push_back({{{0,0,14,0},{2000,0,14,2000}},{{1,1,600}},2000,false});
    F.Roads.push_back({{{2000,3.7,14,0},{0,3.7,14,2000}},{{1,1,1400}},2000,false});
    for (int I=0;I<2;++I) for (double S=50;S<1930;S+=10.)
    {
        const auto P=F.Roads[I].At(S);
        F.Sites.push_back({I,S,P.X,P.Y});
    }
    return F;
}

void Violations()
{
    auto F=Street();
    const Occupant Here{401,0,0,0,0};
    Chase C;
    for (int I=0;I<80;++I) C.Advance(.1,F,Here,nullptr,false,0.);
    assert(!C.Stars && !C.Count());
    C.Advance(.1,F,Here,nullptr,true,0.);
    assert(C.Stars==1 && C.Count()==1);
    for (int I=0;I<25;++I) C.Advance(.1,F,Here,nullptr,true,0.);
    assert(C.Stars==1);
    auto& A=F.Slots[0];
    A.Path=0;
    A.Car=F.Roads[0].Sample(405.,1);
    A.Car.Wreck=true;
    for (int J=0;J<25;++J) C.Advance(.1,F,Here,nullptr,true,0.);
    assert(C.Stars==2);
    C.Reset();
    A={};
    for (int Sign:{1,-1})
    {
        auto P=Here;
        P.Heading=Sign>0 ? 0. : Pi;
        P.Vx=Sign>0 ? 21. : -11.;
        for (int J=0;J<26;++J)
        {
            C.Advance(.1,F,P,nullptr,false,0.);
            P.X+=.1*P.Vx;
            if (J<24) assert(C.Stars==0);
        }
        assert(C.Stars==1 && C.Ahead.Path==0);
        C.Reset();
    }
    for (double Clock:{8.,15.,23.,35.})
    {
        F.Seconds=Clock;
        C.Advance(.1,F,{582,0,0,14,0},nullptr,false,0.);
        C.Advance(.1,F,{583.4,0,0,14,0},nullptr,false,0.);
        assert(C.Stars==int(Clock>17.));
        C.Reset();
    }
}

void Levels()
{
    auto F=Street();
    Chase C;
    Occupant Player{400.,0.,0.,12.,0.};
    for (int N=0;N<=5;++N)
    {
        C.SetStars(N);
        C.Advance(0,F,Player,nullptr,false,0.);
        assert(C.Stars==N && C.Count()==N);
        for (int I=0;I<N;++I)
        {
            const auto& A=C.Units[I];
            assert(A.Car.Type==(I==2 ? 1 : 6));
            assert(Chase::Model(I)==(I==2 ? 18 : I==4 ? 19 : 6));
            assert(Locate(F,Body(A.Car)).Gap<.001);
            for (int J=0;J<I;++J) assert(!PosadkaTraffic::Touch(A.Car,Body(C.Units[J].Car)));
        }
    }
    const double Start=C.Units[0].Car.X;
    for (int J=0;J<80;++J)
    {
        C.Advance(.05,F,Player,nullptr,false,.25);
        Player.X+=.6;
    }
    assert(C.Units[0].Car.X-Start>60 && C.InSight);
    C.SetStars(1);
    for (int J=0;J<310;++J)
    {
        F.Seconds=0.;
        C.Advance(.1,F,Player,nullptr,false,.1);
        Player.X+=1.2;
    }
    assert(C.Stars==2 && C.Count()==2);
    World Cover;
    Cover.Hidden=[](void*,int,const Occupant&){return true;};
    for (int J=0;J<125;++J) C.Advance(.1,F,Player,nullptr,false,0.,Cover);
    assert(C.Stars==1 && C.Lost>=12.);
    for (int J=0;J<80;++J) C.Advance(.1,F,Player,nullptr,false,0.,Cover);
    assert(C.Stars==0 && !C.Count() && !C.Lost);
    C.SetStars(10);
    assert(C.Stars==5);
    C.Reset();
    assert(!C.Count() && !C.Stars && C.Seconds==0.);
}

void Collision()
{
    auto F=Street();
    Chase C;
    C.SetStars(1);
    auto& A=C.Units[0];
    A.Path=0;
    A.S=494.;
    A.Car=F.Roads[0].Sample(A.S,6);
    A.Car.Speed=18.;
    PosadkaDrive::State Driver;
    assert(PosadkaDrive::ConfigureStock(Driver,0));
    World Scene;
    Scene.Context=&Driver;
    Scene.Impact=[](void* Context,int I,Pose& P)
    {
        if (I) return;
        auto& Drive=*static_cast<PosadkaDrive::State*>(Context);
        PosadkaPair::Contact Q;
        PosadkaPair::Resolve(Drive,0,{500.,0.},P,Q);
    };
    for (int J=0;J<20;++J) C.Advance(.05,F,{500.,0.,0.,0.,0.},nullptr,false,0.,Scene);
    assert(A.Car.Wreck && Driver.Vx>1. && C.Stars==2 && A.SlideTime>0.);
    for (double Wet:{0.,1.})
    {
        C.Reset();
        C.SetStars(1);
        for (int J=0;J<180;++J)
        {
            C.Advance(.1,F,{500.,0.,0.,0.,0.},nullptr,false,Wet);
            assert(A.Car.X<495.);
        }
        assert(A.Car.X>494. && A.Car.Speed<.02);
    }
    C.Reset();
    C.SetStars(1);
    Scene.Blocked=[](void*,int,const Pose&,const Pose& To){return To.X>450.;};
    for (int J=0;J<35;++J) C.Advance(.1,F,{500.,0.,0.,0.,0.},nullptr,false,0.,Scene);
    assert(A.Car.X<=450 && A.Car.Brake && A.Car.Speed==0.);
}

void RealRoads(const std::string& Path)
{
    std::ifstream File(Path,std::ios::binary);
    const std::vector<std::uint8_t> Buf{std::istreambuf_iterator<char>(File),{}};
    Flow F;
    assert(F.Load(Buf.data(),Buf.size()));
    // Все пять стартов карты и контрольный въезд перед светофором.
    const Occupant Starts[]={{101.19867,-122.0154,-83.418*Pi/180,0,0},{44.389,-471.082,91.903*Pi/180,0,0},
        {36.834,155.775,-172.45*Pi/180,0,0},{-204.223,-7.588,-176.86*Pi/180,0,0},
        {-419.406,-340.624,49.45*Pi/180,0,0},PosadkaTraffic::CrossingStart};
    for (auto Player:Starts)
    {
        F.Reset(Player);
        Chase C;
        C.SetStars(5);
        C.Advance(0,F,Player,nullptr,false,.4);
        assert(C.Count()==5 && C.Ahead.Path>=0);
        const auto LocateStart=C.Ahead;
        for (int J=0;J<200;++J)
        {
            F.Advance(.05,Player,nullptr,.4);
            C.Advance(.05,F,Player,nullptr,false,.4);
            for (const auto& A:C.Units) if (A.Active())
            {
                assert(std::isfinite(A.Car.X+A.Car.Y+A.Car.Steer+A.Car.Speed+A.Car.Heading));
                assert(A.Car.Speed>=0 && A.Car.Speed<50 && std::abs(A.Car.Steer)<.61);
            }
        }
        std::cout<<"route "<<LocateStart.Path<<" distance "<<LocateStart.Gap<<" counts "<<C.Count()<<" seen "<<C.InSight<<'\n';
    }
}
}

int main(int argc,char** argv)
{
    Violations();
    Levels();
    Collision();
    RealRoads(argc>1 ? argv[1] : "unreal/Content/PosadkaData/runtime/traffic.bin");
    std::cout<<"Pursuit OK: levels 0-5, speed, lane, signal, crash, escape, 6 starts\n";
}
