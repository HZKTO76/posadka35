// Из unreal/. Поставить -I <папка с прежним PosadkaPursuit.h> первым для сравнения.
// g++ -std=c++20 -O2 -I Source/Posadka35 Tests/PatrolEntry.cpp -o Saved/PatrolEntry
// Saved/PatrolEntry > Saved/PatrolEntry.csv
// Для старого заголовка использовать --before. Только он отключает
// итоговый порог точности и выводит прежние выезды из полосы.
// Синтетический поворот на 90 градусов или прямая, один допустимый Site.
// Физика Chase. Не измеряет видимость, коллизии UE или сцепление реальной машины.
#include "PosadkaPursuit.h"
#include <iomanip>
#include <iostream>
#include <numbers>
#include <stdexcept>
#include <string_view>

namespace
{
using namespace PosadkaTraffic;
using PosadkaPursuit::Chase;
constexpr double Offset=1.30,HalfRoad=2.75,Approach=120.;
constexpr double Pi=std::numbers::pi;

void Check(bool Condition)
{
    if(!Condition) throw std::runtime_error("PatrolEntry failed");
}

// Ось идёт по +X и начинается поворотом от (0,0) к (R, ±R).
// Полосы со смещением 1,30 м, аналогично стенду NorthTraffic.
struct Street
{
    int Turn;
    double Radius;
    Route Lane(bool Opposite) const
    {
        Route R;
        const double Y=Opposite ? -Offset : Offset;
        R.Path={{-Approach,Y,14.,0.},{0.,Y,14.,0.}};
        if(Turn)
        {
            const double L=Radius-Turn*Y;
            for(int I=1;I<=64;++I)
            {
                const double A=.5*Pi*I/64.;
                R.Path.push_back({L*std::sin(A),Turn*(Radius-L*std::cos(A)),14.,0.});
            }
            R.Path.push_back({L,Turn*(Radius+480.),14.,0.});
        }
        else R.Path.push_back({480.,Y,14.,0.});
        if(Opposite) std::reverse(R.Path.begin(),R.Path.end());
        for(std::size_t K=1;K<R.Path.size();++K)
        {
            const auto& A=R.Path[K-1];
            auto& B=R.Path[K];
            B.S=A.S+std::hypot(A.X-B.X,A.Y-B.Y);
        }
        R.Length=R.Path.back().S;
        return R;
    }
    double Right(double X,double Y) const
    {
        if(!Turn || X<=0.) return Y;
        if(Turn*Y>=Radius) return Turn*(Radius-X);
        return Turn*(Radius-std::hypot(X,Y-Turn*Radius));
    }
};

struct Stats
{
    double Error=0.,Axis=100.,Edge=100.,MaxSpeed=0.,Launch=0.,Brake=0.,Yaw=0.;
    void Measure(const Street& Road,const Pose& P)
    {
        MaxSpeed=std::max(MaxSpeed,P.Speed);
        Error=std::max(Error,std::abs(Road.Right(P.X,P.Y)-Offset));
        const auto Box=Body(P);
        const double C=std::cos(P.Heading),S=std::sin(P.Heading);
        for(double X:{-Box.HalfLength,0.,Box.HalfLength}) for(double Y:{-Box.HalfWidth,Box.HalfWidth})
        {
            const double Side=Road.Right(P.X+C*X-S*Y,P.Y+S*X+C*Y);
            Axis=std::min(Axis,Side);
            Edge=std::min(Edge,HalfRoad-Side);
        }
    }
};

bool Test(const Street& Road,int Hz,int Wet,int Unit,double Distance,double Speed)
{
    Flow F;
    F.Roads={Road.Lane(false),Road.Lane(true)};
    const auto& R=F.Roads[0];
    const double Start=Approach-Distance;
    const auto Site=R.At(Start);
    F.Sites={{0,Start,Site.X,Site.Y}};
    const auto Player=[&](double T)
    {
        auto P=R.Sample(Start+75.+T*Speed,3);
        P.Speed=Speed;
        return Body(P);
    };
    Chase C;
    C.SetStars(Unit+1);
    for(int I=0;I<Chase::Capacity;++I) if(I!=Unit) C.Units[I].Retry=60.;
    const int Model=Chase::Model(Unit);
    const auto Spec=PosadkaPursuit::Limits(Model);
    const double Accel=Spec.Launch*(1.-.27*Wet),Decel=Spec.Brake*(1.-.32*Wet),Grip=Spec.Grip*(1.-.34*Wet);
    // Сначала проверяем отказ при попадании Site в кадр на отдельной копии.
    auto VisibleSite=C;
    PosadkaPursuit::World W;
    W.OnCamera=[](void*,const Pose&){ return true; };
    VisibleSite.Advance(0.,F,Player(0.),nullptr,false,Wet,W);
    Check(!VisibleSite.Count());
    C.Advance(0.,F,Player(0.),nullptr,false,Wet);
    const auto& A=C.Units[Unit];
    Check(C.Count()==1 && A.Path==0 && A.S==Start && A.Car.X==Site.X && A.Car.Y==Site.Y);
    const auto Cruise=std::clamp(Speed+4.,10.,18.);
    const auto Spawn=A.Car.Speed;
    Check(Spawn>0. && Spawn<=Cruise+1.e-8 && (Road.Turn || std::abs(Spawn-Cruise)<1.e-8));
    const double Exit=R.Path[R.Path.size()-2].S;
    const double Finish=Exit+(Road.Turn ? 15. : 30.);
    Stats M;
    M.Measure(Road,A.Car);
    int K=0;
    for(;K<Hz*18 && A.S<Finish;++K)
    {
        const auto Old=A.Car;
        const auto Time=C.Seconds;
        C.Advance(1./Hz,F,Player(double(K+1)/Hz),nullptr,false,Wet);
        Check(C.Count()==1 && A.Path==0);
        const double Dt=C.Seconds-Time;
        if(Dt<=0.) continue;
        const auto& P=A.Car;
        M.Measure(Road,P);
        M.Launch=std::max(M.Launch,(P.Speed-Old.Speed)/Dt);
        M.Brake=std::max(M.Brake,(Old.Speed-P.Speed)/Dt);
        const double Angle=std::abs(std::remainder(P.Heading-Old.Heading,2.*Pi));
        M.Yaw=std::max(M.Yaw,Angle/Dt);
        Check(P.Speed>=0. && P.Speed<=Spec.Maximum && M.Launch<=Accel+1.e-7 && M.Brake<=Decel+1.e-7);
        Check(M.Yaw<=1.25+1.e-7 && std::hypot(P.X-Old.X,P.Y-Old.Y)<=Spec.Maximum*Dt+1.e-7);
        if(Dt<=Flow::Tick+1.e-8) Check(Angle*P.Speed<=Dt*Grip+1.e-8);
    }
    std::cout<<Hz<<','<<Wet<<','<<Model<<','<<Road.Turn<<','<<Road.Radius<<','<<Distance<<','<<Speed
             <<','<<Spawn<<','<<M.MaxSpeed<<','<<M.Launch<<','<<M.Brake<<','<<M.Yaw<<','<<M.Error
             <<','<<M.Axis<<','<<M.Edge<<','<<(A.S>=Finish)<<','<<double(K)/Hz<<'\n';
    const double Radius=Road.Radius-Road.Turn*Offset;
    const bool SafeSpeed=!Road.Turn || Distance>0. || Spawn*Spawn<=Grip*Radius;
    return A.S>=Finish && SafeSpeed && M.Axis>=0. && M.Edge>=0. && M.Error<=.30;
}
}

int main(int Argc,char** Argv)
{
    const bool Before=Argc==2 && std::string_view(Argv[1])=="--before";
    if(Argc!=1 && !Before) return 2;
    int Failed=0;

    std::cout<<std::setprecision(9)<<"fps,wet,model,turn,radius_m,approach_m,target_mps,spawn_mps,peak_mps,"
        "accel_mps2,brake_mps2,yaw_rps,lane_error_m,axis_margin_m,edge_margin_m,finished,time_s\n";
    for(int Hz:{30,60,120}) for(int Wet:{0,1}) for(int Id:{0,2,4})
    {
        for(double Speed:{0.,10.,14.}) Failed+=!Test({0,0.},Hz,Wet,Id,0.,Speed);
        for(double Radius:{8.,10.,16.}) for(int Sign:{-1,1})
            for(double Distance:{0.,2.,6.,12.,25.,60.}) Failed+=!Test({Sign,Radius},Hz,Wet,Id,Distance,14.);
    }
    std::cerr<<"PatrolEntry failed accuracy checks "<<Failed<<" / 702\n";
    return std::cout && (Before || !Failed) ? 0 : 1;
}
