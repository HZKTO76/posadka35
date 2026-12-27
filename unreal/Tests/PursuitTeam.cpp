// Реальный узел №50 traffic.bin и контролируемые помехи на модельной улице.
#include "../Source/Posadka35/PosadkaPursuit.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <iterator>
#include <numbers>
using namespace PosadkaPursuit;
using PosadkaTraffic::Body;

namespace
{
double At(const Route& R,int Id)
{
    for(auto J:R.Lights) if(J.Id==Id) return J.Gap;
    assert(false);
    return -1.;
}

void Place(const Flow& F,Patrol& U,int Path,double S,double Speed)
{
    U.Path=Path;
    U.S=S;
    U.Car=F.Roads[Path].Sample(S,6);
    U.Car.Speed=Speed;
}

void Meeting(const Flow& F,int Hz,double Wet,std::ostream* Csv)
{
    const auto& Main=F.Roads[0];
    const double Cross=At(Main,50);
    const auto Node=Main.At(Cross);
    Chase C;
    C.SetStars(3);
    Place(F,C.Units[0],0,Cross-146.,14.);
    Place(F,C.Units[1],2,At(F.Roads[2],50)-62.,13.);
    Place(F,C.Units[2],3,At(F.Roads[3],50)-85.,9.);
    double Arrival=-1.,TurnAt=-1.,Min=200.,MaxStep=0.,MaxDelta=0.;
    for(int K=0;K<=Hz*9;++K)
    {
        const double Time=double(K)/Hz;
        auto Car=Main.Sample(Cross-108.+12.*Time,6);
        Car.Speed=12.;
        auto& U=C.Units[1];
        const auto Old=U.Car;
        C.Advance(K ? 1./Hz : 0.,F,Body(Car),nullptr,false,Wet);
        assert(C.Count()==3 && C.InSight);
        for(int I=0;I<3;++I)
        {
            const auto& A=C.Units[I].Car;
            assert(!PosadkaTraffic::Touch(A,Body(Car)));
            for(int J=0;J<I;++J) assert(!PosadkaTraffic::Touch(A,Body(C.Units[J].Car)));
        }
        if(Csv)
        {
            *Csv<<Time<<','<<Node.X<<','<<Node.Y<<','<<Car.X<<','<<Car.Y<<','<<Car.Speed;
            for(int I=0;I<3;++I)
            {
                const auto& A=C.Units[I];
                const auto Role=A.Task.Role;
                const char* Name=!K ? "start" : Role==Duty::Contact ? "contact" :
                    Role==Duty::Intercept ? "intercept" : Role==Duty::Cover ? "cover" : "search";
                *Csv<<','<<A.Car.X<<','<<A.Car.Y<<','<<A.Car.Speed<<','<<A.Path<<','<<Name
                    <<','<<std::max(0.,PosadkaTraffic::Overlap(A.Car,Body(Car)));
            }
            *Csv<<'\n';
        }
        const auto& P=U.Car;
        if(K==Hz)
        {
            assert(C.Units[0].Task.Role==Duty::Contact && U.Task.Role==Duty::Intercept);
            assert(U.Task.Junction==50 && U.Next.Path==0 && C.Units[2].Task.Role==Duty::Cover);
        }
        const double D=std::hypot(P.X-Node.X,P.Y-Node.Y);
        if(D<8. && Arrival<0.) Arrival=Time;
        if(U.Path==0 && TurnAt<0.) TurnAt=Time;
        MaxStep=std::max(MaxStep,std::hypot(P.X-Old.X,P.Y-Old.Y));
        MaxDelta=std::max(MaxDelta,std::abs(P.Speed-Old.Speed));
        Min=std::min(Min,D);
    }
    std::printf("%d,%.0f,%.3f,%.3f,%.3f,%.3f,%.3f\n",Hz,Wet,Arrival,TurnAt,Min,MaxStep,MaxDelta);
    assert(Arrival>0. && Arrival<8. && TurnAt>0. && TurnAt<8. && Min<6.);
    const int Steps=Hz==30 ? 2 : 1;
    assert(MaxStep<=Limits(6).Maximum*Steps*Flow::Tick);
    assert(MaxDelta<=Limits(6).Brake*Steps*Flow::Tick+.0001);
    // Изменение маршрута фиксируется единственным наблюдателем.
    World W;
    W.Hidden=[](void*,int I,const Occupant&){return I!=1;};
    const auto Side=Body(F.Roads[2].Sample(At(F.Roads[2],50)+9.,6));
    for(int J=0;J<Hz/2;++J) C.Advance(1./Hz,F,Side,nullptr,false,Wet,W);
    assert(C.Ahead.Path==2 && C.Units[1].Task.Role==Duty::Contact);
    assert(C.Units[0].Task.Role==Duty::Intercept);
}

Flow Street()
{
    Flow F;
    F.Roads={{{{0,0,14,0},{320,0,14,320}}, {},320,false},
             {{{320,3.6,14,0},{0,3.6,14,320}}, {},320,false}};
    return F;
}

void EscapeLane(int Hz,double Wet,bool Closed)
{
    auto F=Street();
    auto& Wreck=F.Slots[0];
    Wreck.Path=0;
    Wreck.Car=F.Roads[0].Sample(160.,6);
    Wreck.Car.Wreck=true;
    if(Closed)
    {
        auto& Other=F.Slots[1];
        Other.Path=1;
        Other.Car=F.Roads[1].Sample(150.,1);
    }
    Chase C;
    C.SetStars(1);
    auto& U=C.Units[0];
    Place(F,U,0,105.,13.);
    for(int K=0;K<Hz*11;++K)
    {
        C.Advance(1./Hz,F,{218.,0,0,0,0},nullptr,false,Wet);
        assert(U.Active() && !PosadkaTraffic::Touch(U.Car,Body(Wreck.Car)));
        if(Closed && K<4*Hz) assert(U.Car.X<156.);
        if(Closed && K==4*Hz) F.Slots[1]={};
    }
    assert(U.Car.X>175. && std::abs(U.Car.Y)<1.);
}

void Reverse(int Hz,double Wet)
{
    auto F=Street();
    Chase C;
    C.SetStars(1);
    auto& A=C.Units[0];
    Place(F,A,0,274.,14.);
    for(int K=0;K<Hz*14;++K)
    {
        const auto P=A.Car;
        C.Advance(1./Hz,F,{226.,3.6,std::numbers::pi,0,0},nullptr,false,Wet);
        assert(A.Active() && A.Car.X<320. && std::hypot(P.X-A.Car.X,P.Y-A.Car.Y)<1.);
    }
    assert(A.Path==1 && A.Car.X<270. && std::abs(A.Car.Y-3.6)<1.);
}
}

int main(int Argc,char** Argv)
{
    std::ifstream Data(Argc>1 ? Argv[1] : "Content/PosadkaData/runtime/traffic.bin",std::ios::binary);
    const std::vector<std::uint8_t> Buf{std::istreambuf_iterator<char>(Data),{}};
    Flow F;
    assert(F.Load(Buf.data(),Buf.size()));
    std::ofstream Csv;
    if(Argc>2)
    {
        Csv.exceptions(std::ios::failbit|std::ios::badbit);
        Csv.open(Argv[2]);
        Csv<<"seconds,node_x,node_y,player_x,player_y,player_mps";
        for(int I=0;I<3;++I)
            Csv<<",u"<<I<<"_x,u"<<I<<"_y,u"<<I<<"_mps,u"<<I<<"_path,u"<<I<<"_role,u"<<I<<"_overlap_m";
        Csv<<'\n'<<std::fixed<<std::setprecision(6);
    }
    std::puts("fps,wet,arrival_s,turn_s,closest_m,max_step_m,max_speed_change_mps");
    for(double Wet:{0.,1.}) for(int Hz:{30,60,120})
    {
        Meeting(F,Hz,Wet,Csv.is_open() && Hz==60 && !Wet ? &Csv : nullptr);
        Reverse(Hz,Wet);
        EscapeLane(Hz,Wet,false);
        EscapeLane(Hz,Wet,true);
    }
}
