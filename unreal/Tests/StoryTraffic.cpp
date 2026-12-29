// Из unreal/ — c++ -std=c++20 -O2 Tests/StoryTraffic.cpp -o /tmp/StoryTraffic && /tmp/StoryTraffic
// Второй герой ждёт у припаркованной машины. Видимость проверяется только по игроку.
#include "../Source/Posadka35/PosadkaPursuit.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaPursuit;
constexpr Occupant Parked{312.,5.,0.,0.,0.};
constexpr Occupant Walker{380.,0.,0.,0.,0.,true};
constexpr Occupant Companion{312.,0.,0.,0.,0.,true};

Flow Street()
{
    Flow F;
    F.Roads.push_back({{{0,0,14,0},{1000,0,14,1000}},{},1000,false});
    return F;
}

void Spawn()
{
    auto F=Street();
    F.Sites={{0,310.,310.,0.}};
    World Scene;
    Scene.Companion=&Companion;
    Chase C;
    C.SetStars(1);
    C.Advance(0.,F,Parked,&Walker,false,0.,Scene);
    assert(!C.Count() && C.Last.X==Walker.X);
    Scene.Companion=nullptr;
    for (int I=0;I<4;++I) C.Advance(.25,F,Parked,&Walker,false,0.,Scene);
    assert(C.Count()==1 && C.InSight);

    // Изолируем проверку Others от собственного запрета появления рядом с машиной игрока.
    auto Far=Parked;
    Far.X=490.;
    for (int I=0;I<30;++I) F.Advance(Flow::Tick,Far,nullptr,0.,{&Companion,1});
    assert(!F.Slots[0].Active());
    for (int I=0;I<30;++I) F.Advance(Flow::Tick,Far,nullptr,0.);
    assert(F.Slots[0].Active());
}

void Approach(int Hz,double Wet,bool Wreck)
{
    const auto Road=Street();
    auto Civil=Road;
    Chase C;
    C.SetStars(1);
    auto& Patrol=C.Units[0];
    auto& Car=Civil.Slots[0];
    Patrol.Path=Car.Path=0;
    Patrol.S=Car.S=300.;
    Patrol.Car=Car.Car=Road.Roads[0].Sample(300.,3);
    Patrol.Car.Type=6;
    for (auto* P:{&Patrol.Car,&Car.Car})
    {
        P->Speed=16.;
        P->Wreck=Wreck;
        if (Wreck) P->SlideX=P->Speed;
    }
    World Scene;
    Scene.Companion=&Companion;
    Scene.Hidden=[](void*,int,const Occupant& Target)
    {
        assert(Target.Foot && Target.X>=Walker.X);
        return true;
    };
    auto Player=Walker;
    for (int I=0;I<Hz+Hz/2;++I)
    {
        C.Advance(1./Hz,Road,Parked,&Player,false,Wet,Scene);
        Civil.Advance(1./Hz,Parked,&Player,Wet,{&Companion,1});
        Player.X+=1./Hz;
        assert(!C.InSight && C.Last.X==Walker.X && C.Lost>0.);
        assert(!PosadkaTraffic::Touch(Patrol.Car,Companion));
        assert(!PosadkaTraffic::Touch(Car.Car,Companion));
    }
    for (const auto* P:{&Patrol.Car,&Car.Car})
        assert(P->Brake && P->Speed==0. && P->X>307. && P->X<=Companion.X-2.84);

    // Задняя кромка уже касается защитного контура. Разрешаем удалиться.
    if (!Wreck)
    {
        auto Behind=Companion;
        Behind.X=Patrol.Car.X-2.;
        assert(PosadkaTraffic::Touch(Patrol.Car,Behind));
        Scene.Companion=&Behind;
        for (int I=0;I<Hz;++I) C.Advance(1./Hz,Road,Parked,&Player,false,Wet,Scene);
        assert(!PosadkaTraffic::Touch(Patrol.Car,Behind) && Patrol.Car.Speed>0.);
    }
}
}

int main()
{
    Spawn();
    for (double Wet:{0.,1.}) for (int Hz:{30,60,120})
    {
        Approach(Hz,Wet,false);
        Approach(Hz,Wet,true);
        std::printf("%d Hz wet=%.0f companion clear, pursuit target unchanged\n",Hz,Wet);
    }
}
