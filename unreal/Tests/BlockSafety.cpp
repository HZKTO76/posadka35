// Из unreal/ — c++ -std=c++20 -O2 Tests/BlockSafety.cpp -o /tmp/blocks && /tmp/blocks
// Прямой участок без уклона. Динамика игрока 120 Гц, движение ДПС 60 Гц.
// Вывод CSV — метры до поста и запас до крайней иглы в момент проезда.
#include "../Source/Posadka35/PosadkaRoadblock.h"
#include "../Source/Posadka35/PosadkaLineup.h"
#include <cassert>
#include <cstdio>
#include <numbers>

namespace
{
using namespace PosadkaRoadblock;
using PosadkaPursuit::Chase;
constexpr auto Accept=[](const Pose&){ return true; };

Flow Straight()
{
    Flow F;
    F.Roads.push_back({{{0,0,14,0},{1500,0,14,1500}}, {},1500,false});
    return F;
}

void Forbidden()
{
    Flow F=Straight();
    Occupant P{500,0,0,30,0};
    Chase C;
    C.SetStars(3);
    C.InSight=true;
    C.Ahead={0,500,0,1};
    const auto CanPlace=[&]()
    {
        Block B;
        B.Advance(.1,F,C,P,Accept,1.);
        return B.Active();
    };
    assert(CanPlace());
    C.Lost=.1;
    C.InSight=false;
    assert(!CanPlace());
    C.Lost=0.;
    C.InSight=true;
    P.Vx=50.;
    assert(!CanPlace()); // остановка на мокрой дороге дальше границы установки
    P.Vx=-10.;
    assert(!CanPlace());
    P.Vx=30.;
    // Стоящие машины занимают свободный створ у всех кандидатов,
    // затем вместо них приближается встречная машина.
    for (int I=0;I<4;++I)
    {
        auto& A=F.Slots[I];
        A.Path=0;
        A.Car={640.+24.*I,Bypass,std::numbers::pi};
    }
    assert(!CanPlace());
    F.Slots={};
    F.Slots[0].Path=0;
    F.Slots[0].Car={730.,Bypass,std::numbers::pi,16.};
    assert(!CanPlace());
    F.Slots={};
    // За изгибом концы дороги сонаправлены, но створ не виден.
    auto& R=F.Roads[0];
    R.Path={{0,0,14,0},{520,0,14,520},{532,9,14,535},{544,0,14,550},{1500,0,14,1506}};
    R.Length=1506.;
    assert(!CanPlace());
    F=Straight();
    Block B;
    B.Advance(.1,F,C,P,[](const Pose&){ return false; });
    assert(!B.Active() && B.Wait>0.);
    B.Reset();
    B.Advance(.1,F,C,P,Accept);
    P.X=B.Origin.X-6.; // вход из двора под самой лентой
    B.Advance(.1,F,C,P,Accept);
    assert(B.Active() && !B.Reach);
    P.X=B.Origin.X-28.;
    P.Y=7.;
    B.Advance(.1,F,C,P,Accept);
    assert(!B.Reach);
    P.X=B.Origin.X-54.;
    P.Y=0.;
    auto& Wreck=F.Slots[0];
    Wreck.Path=0;
    Wreck.Car={B.Origin.X-12.,Bypass,0.};
    Wreck.Car.Wreck=true;
    B.Advance(.1,F,C,P,Accept);
    assert(!B.Reach); // в проходе появилась авария
    F.Slots={};
    B.Advance(.1,F,C,P,Accept);
    assert(B.Reach>0.);
}

// Нижняя граница зазора между шипом и габаритом с учётом угла машины.
double Clearance(const Pose& P)
{
    return EndY-P.Y-.95*std::abs(std::cos(P.Heading))-2.34*std::abs(std::sin(P.Heading));
}

double Driver(Flow& F,Chase& C,Block& B,int FPS,double Wet)
{
    using namespace PosadkaDrive;
    constexpr int Id=PosadkaLineup::Torp;
    State D;
    D.Spec=PosadkaLineup::Cars[Id].Spec;
    D.HalfTrack=.01*PosadkaLineup::Hub(1,Id).Y;
    D.RearHalfTrack=.01*PosadkaLineup::Hub(3,Id).Y;
    D.SetRoadWetness(Wet,true);
    D.Gear=5;
    D.Vx=30.;
    Contact Wheels[4];
    for (int I=0;I<4;++I)
    {
        const auto H=PosadkaLineup::Hub(I,Id);
        Wheels[I]={.01*H.X,.01*H.Y,0.,true};
    }
    double X=500.,Y=0.,Z=0.,Gap=10.;
    Pose Old{X,Y,0.};
    for (int K=0;K<120*16 && X<B.Origin.X+8.;++K)
    {
        const double Range=B.Origin.X-X;
        if (K%(120/FPS)==0)
        {
            B.Advance(1./FPS,F,C,{X,Y,D.Yaw,D.Vx,D.Vy},Accept,Wet);
            assert(B.Active());
            const Pose Now{X,Y,D.Yaw};
            assert(!B.Barrier(Old,Now));
            Old=Now;
            if (std::abs(Range+StripX)<2.4) Gap=std::min(Gap,Clearance(Now));
            for (int I=0;I<4;++I)
            {
                const auto& W=Wheels[I];
                const double U=W.X*std::cos(D.Yaw)-W.Y*std::sin(D.Yaw);
                const double V=W.X*std::sin(D.Yaw)+W.Y*std::cos(D.Yaw);
                assert(!B.Crossed(I,{U-Range,Y+V,true}));
            }
        }
        // После времени реакции тормозим, затем перестраиваемся по
        // свободной дуге. Меняем только педаль и руль штатного 2114.
        const bool React=K*StepTime>1.45+.22*Wet;
        const double Pedal=React && D.Forward()>13. ? -1. : 0.;
        const double Turn=std::atan2(Detour(Range-11.)-Y,11.)-D.Yaw;
        const double Steering=std::clamp(Turn*1.35,-1.,1.);
        D.Advance({Pedal,Steering},Road(Wheels,D.Pitch,D.Roll),Z);
        X+=D.Vx*StepTime;
        Y+=D.Vy*StepTime;
    }
    assert(X>B.Origin.X+7. && B.Reach==1. && Gap>.2 && Gap<1.);
    return Gap;
}

double Police(int FPS,double Wet,bool Reverse)
{
    Flow F=Straight();
    F.Roads.push_back({{{1500,0,14,0},{0,0,14,1500}},{},1500,false});
    const int Sign=Reverse ? -1 : 1;
    Block B;
    B.Path=0;
    B.Origin={750,0,0};
    B.PreviousReach=B.Reach=1.;
    PosadkaPursuit::World Scene;
    Scene.Context=&B;
    Scene.Blocked=[](void* Ptr,int,const Pose& From,const Pose& To)
    {
        return static_cast<Block*>(Ptr)->Barrier(From,To);
    };
    Scene.Guide=[](void* Ptr,const Pose& Car,Pose& Aim,double& Goal,double Rain)
    {
        static_cast<Block*>(Ptr)->Guide(Car,Aim,Goal,Rain);
    };
    Chase C;
    C.SetStars(1);
    auto& A=C.Units[0];
    A.Path=Reverse ? 1 : 0;
    A.S=675.;
    A.Car=F.Roads[A.Path].Sample(A.S,6);
    A.Car.Speed=19.;
    auto Target=PosadkaTraffic::Body(F.Roads[A.Path].Sample(795.,0));
    double Gap=10.;
    for (int K=0;K<12*FPS && Sign*(A.Car.X-750.)<15.;++K)
    {
        C.Advance(1./FPS,F,Target,nullptr,false,Wet,Scene);
        assert(A.Active());
        if (std::abs(A.Car.X-750.-StripX)<2.4)
        {
            Gap=std::min(Gap,Clearance(A.Car));
            assert(A.Car.Speed<=11.1-2.5*Wet);
        }
    }
    assert(Sign*(A.Car.X-750.)>=15. && Gap>.15 && Gap<1.);
    return Gap;
}

void Matrix(int FPS,double Wet)
{
    auto F=Straight();
    Occupant P{500,0,0,30,0};
    for (int Level=0;Level<=5;++Level)
    {
        Chase C;
        C.SetStars(Level);
        C.InSight=true;
        C.Ahead={0,500,0,1};
        Block B;
        B.Advance(1./FPS,F,C,P,Accept,Wet);
        assert(B.Active()==(Level>=3));
        if (!B.Active()) continue;
        const double Initial=B.Distance;
        assert(Initial>=Warning(30,Wet) && Initial<=210.);
        const double Gap=Driver(F,C,B,FPS,Wet);
        const Occupant Next{B.Origin.X+32.,0,0,30,0};
        C.Ahead=PosadkaPursuit::Locate(F,Next);
        B.Advance(1./FPS,F,C,Next,Accept,Wet);
        assert(!B.Active() && !B.Reach && B.Wait>12.);
        const double Delay=B.Wait;
        for (int K=0;K<int(Delay*FPS)-1;++K)
        {
            B.Advance(1./FPS,F,C,Next,Accept,Wet);
            assert(!B.Active());
        }
        B.Advance(2./FPS,F,C,Next,Accept,Wet);
        assert(B.Active());
        C.SetStars(2);
        B.Advance(1./FPS,F,C,Next,Accept,Wet);
        assert(!B.Active() && !B.Wait && !B.Throw);
        const auto Ahead=Police(FPS,Wet,false);
        const auto Back=Police(FPS,Wet,true);
        std::printf("%d,%.0f,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.0f\n",
            FPS,Wet,Level,Warning(30,Wet),Initial,Gap,Ahead,Back,Delay);
    }
}
}

int main()
{
    Forbidden();
    std::puts("fps,wet,stars,min_warning_m,at_m,driver_gap_m,patrol_gap_m,opposing_gap_m,cooldown_s");
    for (int FPS:{30,60,120})
        for (double Wet:{0.,1.}) Matrix(FPS,Wet);
}
