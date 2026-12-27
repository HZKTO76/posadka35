// Из unreal: c++ -std=c++20 -O2 Tests/PursuitVisibility.cpp -o /tmp/visibility
// /tmp/visibility Docs/Search.csv && python3 Docs/Search.py
// Синтетический квартал, метры в мировых осях UE. Один и тот же корпус
// используется для отсечения лучей наблюдения и для запрета движения.
#include "../Source/Posadka35/PosadkaPursuit.h"
#include <cassert>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numbers>

namespace
{
using namespace PosadkaPursuit;
constexpr double HalfPi=std::numbers::pi/2.;

Flow Quarter()
{
    Flow F;
    // Две параллельные улицы. Через 4 с пути игрок может свернуть во двор.
    // На дальней улице за развилкой красный, экипажи его заезд не видят.
    F.Roads={
        {{{0,0,14,0},{552,0,14,552},{1100,0,14,1100}},{{1,0,552}},1100,false},
        {{{0,36,14,0},{350,36,14,350},{432,36,14,432},{466,36,14,466},{552,36,14,552},{1100,36,14,1100}},
            {{5,0,350},{2,0,432},{3,1,466},{4,0,552}},1100,false},
        {{{432,36,12,0},{432,500,12,464}},{{2,0,0}},464,false},
        {{{552,-150,12,0},{552,0,12,150},{552,36,12,186},{552,280,12,430}},
            {{1,0,150},{4,0,186}},430,false},
        // Обратная полоса ведёт экипажи к развилке в обход корпуса.
        {{{1100,39.5,14,0},{552,39.5,14,548},{432,39.5,14,668},{350,39.5,14,750},{0,39.5,14,1100}},
            {{4,0,548},{2,0,668},{5,0,750}},1100,false}
    };
    for(double S=20.;S<=1000.;S+=10.) F.Sites.push_back({0,S,S,0});
    F.Seconds=22.;
    return F;
}

bool Building(double X,double Y,double U,double V)
{
    double Enter=0.,Leave=1.;
    const auto Axis=[&](double A,double B,double Lo,double Hi)
    {
        if(std::abs(B-A)<1.e-10) return A>=Lo && A<=Hi;
        const double L=(Lo-A)/(B-A),R=(Hi-A)/(B-A);
        Enter=std::max(Enter,std::min(L,R));
        Leave=std::min(Leave,std::max(L,R));
        return Enter<=Leave;
    };
    return Axis(X,U,382,501) && Axis(Y,V,9,31);
}

World Scene(Chase& C)
{
    World W;
    W.Context=&C;
    W.Hidden=[](void* Context,int I,const Occupant& Driver)
    {
        const auto& P=static_cast<Chase*>(Context)->Units[I].Car;
        return Building(P.X,P.Y,Driver.X,Driver.Y);
    };
    W.Blocked=[](void*,int,const Pose& A,const Pose& B){return Building(A.X,A.Y,B.X,B.Y);};
    return W;
}

Occupant Drive(double T,bool Turn)
{
    if(!Turn || T<=4.) return {360.+12.*T,36.,0.,12.,0.};
    // Поворот радиуса 24 м без мгновенной смены направления.
    const double H=std::min(HalfPi,(T-4.)*.5);
    return {408.+24.*std::sin(H),36.+24.*(1.-std::cos(H))+12.*std::max(0.,T-4.-2.*HalfPi),
            H,12.*std::cos(H),12.*std::sin(H)};
}

void EqualSearch(const Chase& A,const Chase& B)
{
    assert(A.Stars==B.Stars && A.Lost==B.Lost && A.Count()==B.Count());
    assert(A.Ahead.Path==B.Ahead.Path && A.Ahead.S==B.Ahead.S);
    assert(A.Ahead.Gap==B.Ahead.Gap && A.Ahead.Alignment==B.Ahead.Alignment);
    assert(A.Last.X==B.Last.X && A.Last.Y==B.Last.Y && A.Last.Heading==B.Last.Heading);
    assert(A.Last.Vx==B.Last.Vx && A.Last.Vy==B.Last.Vy);
    for(int I=0;I<Chase::Capacity;++I)
    {
        const auto& U=A.Units[I];
        const auto& V=B.Units[I];
        const auto& P=U.Car;
        const auto& Q=V.Car;
        assert(U.Path==V.Path && U.S==V.S && U.Stopped==V.Stopped && U.Retry==V.Retry);
        assert(U.Task.Role==V.Task.Role && U.Task.Junction==V.Task.Junction);
        assert(U.Task.Goal.Path==V.Task.Goal.Path && U.Task.Goal.S==V.Task.Goal.S);
        assert(U.Next.Path==V.Next.Path && U.Next.Entry==V.Next.Entry && U.Next.Exit==V.Next.Exit);
        assert(P.X==Q.X && P.Y==Q.Y && P.Heading==Q.Heading && P.Speed==Q.Speed);
        assert(P.Steer==Q.Steer && P.Distance==Q.Distance && P.Brake==Q.Brake);
        if(U.Active()) assert(!Building(P.X,P.Y,P.X,P.Y));
    }
}

struct Observation
{
    double LostAt,SeenX,Again;
};

// Координаты экипажей записаны после шага физики, признак видимости — до него.
void Record(std::ostream& Out,double T,const Occupant& Straight,const Occupant& Curve,
            const Chase& A,const Chase& B)
{
    Out<<T<<','<<Straight.X<<','<<Straight.Y<<','<<Curve.X<<','<<Curve.Y;
    for(const auto* C:{&A,&B})
    {
        Out<<','<<C->InSight<<','<<C->Last.X<<','<<C->Last.Y;
        for(int I=0;I<3;++I) Out<<','<<C->Units[I].Car.X<<','<<C->Units[I].Car.Y;
    }
    Out<<'\n';
}

Observation BlindFork(int Hz,double Wet,std::ostream* Csv)
{
    const auto F=Quarter();
    Chase A;
    A.SetStars(3);
    for(int I=0;I<3;++I)
    {
        auto& P=A.Units[I];
        P.Path=0; P.S=356.-25.*I;
        P.Car=F.Roads[0].Sample(P.S,I==2 ? 1 : 6);
        P.Car.Speed=12.;
    }
    Chase B=A;
    World WA=Scene(A),WB=Scene(B);
    double SeenX=0.,LostAt=0.,Again=0.,Separation=0.;
    for(int N=0;N<=20*Hz;++N)
    {
        const double T=double(N)/Hz;
        const auto Straight=Drive(T,false),Curve=Drive(T,true);
        // Независимо проверяем прямую видимость до перемещения патруля.
        bool Clear=false;
        for(const auto& U:A.Units) if(U.Active() && !U.Car.Wreck &&
            Sq(U.Car.X-Straight.X,U.Car.Y-Straight.Y)<125.*125. &&
            !Building(U.Car.X,U.Car.Y,Straight.X,Straight.Y)) Clear=true;
        A.Advance(N ? 1./Hz : 0.,F,Straight,nullptr,false,Wet,WA);
        B.Advance(N ? 1./Hz : 0.,F,Curve,nullptr,false,Wet,WB);
        assert(A.InSight==Clear);
        if(Csv) Record(*Csv,T,Straight,Curve,A,B);
        if(N==Hz)
        {
            assert(A.InSight && B.InSight && A.Last.X==Straight.X);
            assert(A.Units[0].Task.Role==Duty::Contact);
            assert(A.Units[1].Task.Role==Duty::Intercept && A.Units[1].Task.Junction==2);
            assert(A.Units[2].Task.Role==Duty::Cover && A.Units[2].Task.Goal.Path==2);
            for(int I=0;I<3;++I)
                assert(A.Units[I].Next.Path==3 && A.Units[I].Next.Entry==552.);
        }
        if(N<4*Hz && A.InSight) SeenX=A.Last.X;
        if(SeenX && !A.InSight && !LostAt) LostAt=T;
        if(N<4*Hz) continue;
        if(N==8*Hz)
        {
            Separation=std::hypot(Straight.X-Curve.X,Straight.Y-Curve.Y);
            assert(Separation>35. && Locate(F,Straight).Path!=Locate(F,Curve).Path);
        }
        if(N>8*Hz && A.InSight)
        {
            assert(!A.Lost && A.Last.X==Straight.X && A.Last.X>SeenX+40.);
            assert(!B.InSight && B.Last.X==SeenX);
            Again=T;
            break;
        }
        assert(!A.InSight && !B.InSight && LostAt>0.);
        assert(A.Stars==3 && A.Count()==3 && A.Ahead.Path==1);
        assert(A.Last.X==SeenX && A.Last.Y==36. && A.Last.Vx==12. && A.Last.Vy==0.);
        for(int I=0;I<3;++I) assert(A.Units[I].Task.Role==Duty::Search);
        assert(A.Units[0].Task.Goal.Path!=A.Units[1].Task.Goal.Path);
        EqualSearch(A,B);
    }
    assert(Again>8. && Again<LostAt+12. && A.Stars==3);
    std::cout<<"lost "<<LostAt<<" s, fix "<<SeenX<<" m, hidden separation "<<Separation
             <<" m, reacquired "<<Again<<" s; ";
    return {LostAt,SeenX,Again};
}

void Decay(int Hz,double Wet)
{
    const auto F=Quarter();
    const Occupant P{420,0,0,0,0};
    Chase C;
    for(int Stars=0;Stars<=5;++Stars)
    {
        C.SetStars(Stars);
        C.Advance(0,F,P,nullptr,false,Wet);
        assert(C.Stars==Stars && C.Count()==Stars);
        for(int I=0;I<Stars;++I)
            assert(C.Units[I].Active() && Chase::Model(I)==(I==2 ? 18 : I==4 ? 19 : 6));
    }
    C.Advance(1./Hz,F,P,nullptr,false,Wet);
    assert(C.InSight);
    World Closed;
    Closed.Hidden=[](void*,int,const Occupant&){return true;};
    int Expected=5;
    for(int N=1;N<=45*Hz;++N)
    {
        C.Advance(1./Hz,F,P,nullptr,false,Wet,Closed);
        if(C.Stars==Expected) continue;
        assert(C.Stars==Expected-1);
        const double Threshold=12.+8.*(5-Expected);
        const double Time=double(N)/Hz;
        assert(Time>=Threshold-1./Hz && Time<=Threshold+.5);
        --Expected;
        assert(!C.Units[Expected].Active());
        std::cout<<Time<<' ';
    }
    assert(Expected==0 && !C.Count() && !C.Lost && !C.InSight);
    C.SetStars(4);
    C.Advance(1./Hz,F,P,nullptr,false,Wet);
    assert(C.Count()==4);
    C.SetStars(0);
    C.Advance(1./Hz,F,P,nullptr,false,Wet);
    assert(!C.Count() && !C.InSight);
}

void OnCamera(int Hz,double Wet)
{
    const auto F=Quarter();
    Chase C;
    C.SetStars(1);
    const Occupant P{420,0,0,0,0};
    World View;
    View.OnCamera=[](void*,const Pose&){return true;};
    for(int N=0;N<Hz;++N) C.Advance(1./Hz,F,P,nullptr,false,Wet,View);
    assert(!C.Count());
    for(int N=0;N<Hz;++N) C.Advance(1./Hz,F,P,nullptr,false,Wet);
    assert(C.Count()==1 && C.InSight);
    // Экипаж виден в кадре, проезд временно закрыт. Удалять машину нельзя.
    View.Blocked=[](void*,int,const Pose&,const Pose&){return true;};
    const auto Initial=C.Units[0].Car;
    for(int N=0;N<8*Hz;++N)
    {
        C.Advance(1./Hz,F,P,nullptr,false,Wet,View);
        assert(C.Count()==1 && C.Units[0].Car.X==Initial.X && C.Units[0].Car.Y==Initial.Y);
    }
}

void ReleaseInView(int Hz,double Wet)
{
    // Камера может видеть экипажи, когда водитель уже скрылся от них.
    const auto F=Quarter();
    const Occupant P{420,0,0,0,0};
    Chase C;
    C.SetStars(5);
    C.Advance(0.,F,P,nullptr,false,Wet);
    assert(C.Count()==5 && C.InSight);
    World View;
    View.OnCamera=[](void*,const Pose&){return true;};
    View.Hidden=[](void*,int,const Occupant&){return true;};
    View.Blocked=[](void*,int,const Pose&,const Pose&){return true;};
    for(int N=1;N<=45*Hz;++N)
    {
        C.Advance(1./Hz,F,P,nullptr,false,Wet,View);
        const int Expected=N<12*Hz ? 5 : 4-(N-12*Hz)/(8*Hz);
        assert(C.Stars==Expected && C.Count()==Expected);
        for(const auto& U:C.Units) assert(U.Active());
    }
    // Новый вызов не должен удалять ещё видимые отозванные экипажи.
    C.Advance(1./Hz,F,P,nullptr,true,Wet,View);
    assert(C.Stars==1 && C.Count()==1);
    for(const auto& U:C.Units) assert(U.Active());
    View.OnCamera=nullptr;
    C.Advance(1./Hz,F,P,nullptr,true,Wet,View);
    for(int I=1;I<5;++I) assert(!C.Units[I].Active());
}

void Offences(int Hz,double Wet)
{
    const auto F=Quarter();
    for(double Speed:{12.,20.,-10.})
    {
        Chase C;
        for(int N=0;N<3*Hz;++N)
        {
            const Occupant Driver{430.+Speed*N/Hz,0,Speed<0. ? 2.*HalfPi : 0.,Speed,0.};
            C.Advance(1./Hz,F,Driver,nullptr,false,Wet);
            if(N+1<2.5*Hz) assert(!C.Stars);
        }
        assert(C.Stars==int(Speed!=12.));
        if(Speed==20.)
        {
            for(int N=3*Hz;N<15*Hz;++N)
                C.Advance(1./Hz,F,{430.+Speed*N/Hz,0,0,Speed,0},nullptr,false,Wet);
            assert(C.Stars==2);
        }
    }
    Chase C;
    for(int I=0;I<2*Hz;++I)
        C.Advance(1./Hz,F,{440.+10.*I/Hz,36.,0.,10.,0.},nullptr,false,Wet);
    assert(C.Stars==1);
    C.Reset();
    for(int I=0;I<2*Hz;++I) C.Advance(1./Hz,F,{350,0,0,0,0},nullptr,true,Wet);
    assert(C.Stars==1);
}
}

int main(int argc,char** argv)
{
    std::ofstream Csv;
    if(argc>1)
    {
        Csv.exceptions(std::ios::failbit|std::ios::badbit);
        Csv.open(argv[1]);
        Csv<<"seconds,a_x,a_y,b_x,b_y";
        for(char Run:{'a','b'})
        {
            Csv<<','<<Run<<"_visible,"<<Run<<"_last_x,"<<Run<<"_last_y";
            for(int I=0;I<3;++I) Csv<<','<<Run<<I<<"_x,"<<Run<<I<<"_y";
        }
        Csv<<'\n'<<std::fixed<<std::setprecision(6);
    }
    std::cout<<std::fixed<<std::setprecision(3);
    for(double Wet:{0.,1.})
    {
        Observation Initial{};
        for(int Hz:{30,60,120})
        {
            std::cout<<Hz<<" Hz wet="<<Wet<<" ";
            Offences(Hz,Wet);
            OnCamera(Hz,Wet);
            ReleaseInView(Hz,Wet);
            const auto R=BlindFork(Hz,Wet,Csv.is_open() && !Wet && Hz==60 ? &Csv : nullptr);
            if(Hz==30) Initial=R;
            assert(std::abs(Initial.LostAt-R.LostAt)<=.05);
            assert(std::abs(Initial.SeenX-R.SeenX)<=.6);
            assert(std::abs(Initial.Again-R.Again)<=.25);
            Decay(Hz,Wet);
            std::cout<<"s to stars 4..0\n";
        }
    }
}
