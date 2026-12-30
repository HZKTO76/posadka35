// Движение второго пешехода. Координаты центров капсул в см, время в секундах.
// Движение выполняет CharacterMovement. Здесь только направление и предел скорости.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace PosadkaFollow
{
inline constexpr double CallRange=4000.;
struct Point { double X=0,Y=0,Z=0; };
struct Stops
{
    // Передние левый и правый, затем задние левый и правый.
    std::array<Point,4> Corners{},Doors{};
    bool Available=false;
};
struct Order { Point Direction{}; double Speed=0; };

class Trail
{
    std::array<Point,120> Steps{};
    int Write=0,Count=0,Passed=0;
    bool Active=false,HasGoal=false,Direct=false,Walking=false,AtDoor=false,Park=false;
    Point Goal{};
    double Next=0.,Blocked=0.;
    static double Distance(Point A,Point B)
    {
        const double X=A.X-B.X,Y=A.Y-B.Y;
        return std::sqrt(X*X+Y*Y);
    }
    static bool FreeLane(Point A,Point B,Point Other)
    {
        const double X=B.X-A.X,Y=B.Y-A.Y;
        const double Along=std::clamp(((Other.X-A.X)*X+(Other.Y-A.Y)*Y)/std::max(1.,X*X+Y*Y),0.,1.);
        return Along==0. || Distance({A.X+Along*X,A.Y+Along*Y},Other)>72.;
    }
    const Point& At(int I) const {return Steps[(Write+int(Steps.size())-1-I)%int(Steps.size())];}
    void Observe(Point P)
    {
        if (Count && Distance(P,At(0))<50. && std::abs(P.Z-At(0).Z)<20.) return;
        Steps[Write]=P;
        Write=(Write+1)%int(Steps.size());
        Count=std::min(Count+1,int(Steps.size()));
    }

    template<class Probe>
    void Choose(Point Here,Point Leader,bool Grounded,const Stops& Car,Probe& Clear)
    {
        HasGoal=false;
        Direct=false;
        Park=false;
        int Budget=12;
        auto Try=[&](Point P,bool Follow,bool Door)
        {
            if (Budget<=0 || Distance(Here,P)>520.) return false;
            --Budget;
            if ((!Follow && !FreeLane(Here,P,Leader)) || !Clear(Here,P)) return false;
            Goal=P;
            HasGoal=true;
            Direct=Follow;
            Park=Door;
            return true;
        };
        // При посадке выбираем отдельную дверь. Стоящий у неё игрок
        // занимает собственную капсулу даже при проверке без столкновения с ним.
        if (AtDoor && Car.Available)
        {
            std::array<int,4> OrderByDistance{0,1,2,3};
            std::sort(OrderByDistance.begin(),OrderByDistance.end(),[&](int A,int B)
            {
                return Distance(Here,Car.Doors[A])<Distance(Here,Car.Doors[B]);
            });
            for (int I:OrderByDistance)
                if (Distance(Leader,Car.Doors[I])>94. && Try(Car.Doors[I],false,true)) return;
        }
        if (!AtDoor && Grounded && Try(Leader,true,false))
        {
            Passed=0;
            Count=std::min(Count,1);
            return;
        }
        // После поворота ищем самую свежую достижимую точку, без прохода
        // через угол. Более старые точки, оказавшиеся позади, больше не нужны.
        for (int I=0;I<Count && Budget>6;++I)
        {
            const Point P=At(I);
            if (Distance(Here,P)<39. || Distance(Leader,P)<42.) continue;
            if (Try(P,false,false))
            {
                Count=I+1;
                return;
            }
        }
        // Если игрок уже прошёл за поворот, начало следа может быть
        // единственным участком, который виден отсюда.
        if (Count>1)
        {
            int Closest=0;
            for (int I=1;I<Count;++I)
                if (Distance(Here,At(I))<Distance(Here,At(Closest))) Closest=I;
            for (int I=Closest;I>=0 && Budget>4;--I)
            {
                if (Distance(Here,At(I))<39. || Distance(Leader,At(I))<42.) continue;
                if (Try(At(I),false,false)) { Count=I+1; return; }
            }
        }
        // В момент смены героя непрерывного следа ещё нет. Сближаемся
        // только на проверенной части пути. За стену направление не переносим.
        const double Gap=Distance(Here,Leader);
        if (Grounded && Gap>520. && Budget>4)
        {
            const double U=450./Gap;
            if (Try({Here.X+(Leader.X-Here.X)*U,Here.Y+(Leader.Y-Here.Y)*U,
                     Here.Z+(Leader.Z-Here.Z)*U},true,false)) return;
        }
        // При выходе через разные двери ещё нет общего пройденного пути.
        // Обойти машину можно с любого торца, с учётом её длины и направления.
        if (!Car.Available) return;
        double Best=1.e9;
        for (int I=0;I<4 && Budget>0;++I)
        {
            Point P=Car.Corners[I];
            const double D=Distance(Here,P);
            if (D<38.) Passed|=1<<I;
            if ((Passed&(1<<I)) || D>520. || Distance(P,Leader)<77. || !FreeLane(Here,P,Leader)) continue;
            const double Score=D+Distance(P,Leader);
            if (Score>=Best) continue;
            --Budget;
            if (Clear(Here,P)) { Goal=P; HasGoal=true; Best=Score; }
        }
    }
public:
    bool Following() const {return Active;}
    bool WaitingForPath() const {return Active && Blocked>.7;}
    void Reset(){ *this=Trail{}; }
    void Toggle()
    {
        Active=!Active;
        Passed=0;
        HasGoal=Walking=false;
        Next=Blocked=0.;
    }
    template<class Probe>
    Order Step(double Dt,Point Here,Point Leader,bool Grounded,bool NearDoor,bool BothReady,
               const Stops& Car,Probe&& Clear)
    {
        if (!(Dt>0.) || !std::isfinite(Dt)) return {};
        Dt=std::min(Dt,.1);
        const double Gap=Distance(Here,Leader);
        if (Grounded) Observe(Leader);
        if (!Active || !Grounded || BothReady || Gap>CallRange || (!NearDoor && Gap<80.))
        {
            Next=0.;
            HasGoal=Walking=false;
            Blocked=Active && Gap>CallRange ? 1.:0.;
            return {};
        }
        Next-=Dt;
        if (Next<=1.e-6 || AtDoor!=NearDoor)
        {
            AtDoor=NearDoor;
            Choose(Here,Leader,Grounded,Car,Clear);
            Next=HasGoal ? .1:.25;
        }
        if (!HasGoal)
        {
            Blocked+=Dt;
            Walking=false;
            return {};
        }
        Blocked=0.;
        const double D=Distance(Here,Goal);
        const double Remaining=D-(Direct ? 135. : Park ? 4. : 0.);
        const double StopMargin=Direct ? (Walking ? 4. : 28.) : 8.;
        if (Remaining<=StopMargin)
        {
            if (!Direct && !Park) Next=std::min(Next,.033);
            Walking=false;
            return {};
        }
        Walking=true;
        // Плавный подход к собеседнику и торможение до угла. Ограничиваем
        // скорость также при сближении с игроком на обратном пути.
        const double Limit=std::min({490.,std::sqrt(1250.*Remaining),AtDoor ? 185.:std::sqrt(1250.*(Gap-80.))});
        const double Cruise=Direct ? std::clamp(Remaining*2.6,65.,490.) : Park ? 185.:245.;
        return {{(Goal.X-Here.X)/D,(Goal.Y-Here.Y)/D,0.},std::min(Cruise,Limit)};
    }
};
}
