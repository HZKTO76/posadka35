// Из unreal — g++ -std=c++20 -O3 Tests/WheelSupport.cpp -o Saved/WheelSupport
// На один подшаг фиксируем опору одинаковой для здоровой и повреждённой
// машины. Сначала вывешено повреждённое колесо, затем его сосед по оси.
#include "BeadRig.h"
#include <iomanip>
#include <iostream>
#include <string_view>

namespace
{
using namespace BeadTest;
enum class Fault { Spike, Leaking, Torn, Unseated, Bare };
constexpr const char* FaultNames[]={"spike","leaking","torn","unseated","bare"};
struct Trial { bool Reverse, Brake, Turn; };
constexpr Trial Inputs[]={{},{false,true,false},{false,false,true},{false,true,true},
                          {true,false,false},{true,true,false},{true,false,true}};

struct Delta { double Accel, Yaw, Trip; };

Delta Compare(int Id,int I,int Wet,Fault Mode,Trial Move,bool Limit,bool Loaded)
{
    const int Side=I%2 ? 1:-1;
    Rig R(Id,Side,Wet,Impact::Stock);
    auto& D=R.D;
    D.Tyres.RimScale=PosadkaLineup::WheelScale(Id);
    D.Vx=Move.Reverse ? -9. : EntrySpeed;
    D.Gear=Move.Reverse ? -1 : 3;
    PosadkaDrive::Controls Keys;
    if (Move.Brake) Keys.Throttle=Move.Reverse ? 1. : -1.;
    if (Move.Turn)
    {
        D.Vy=1.2*Side; D.YawRate=.19*Side; D.Steer=-.12*Side;
        Keys.Steering=-.7*Side;
    }

    // Два независимых способа снять нагрузку. Во втором луч находит дорогу,
    // но даже на предельном отбое колесо до неё не дотягивается.
    PosadkaDrive::Contact H[4]{};
    const int Lift=Loaded ? (I^1) : I;
    for (int K=0;K<4;++K) H[K]={R.H[K].X,R.H[K].Y,0.,true};
    if (Limit) H[Lift].Height=-D.Rebound()-.06;
    else H[Lift].Hit=false;
    PosadkaDrive::Road Ground(H,D.Pitch,D.Roll);
    double Z=0.,Z0=Z;
    D.Support(Ground,H,1.,Z);
    Check(Ground.Front==(I<2 ? .5 : 1.) && Ground.Rear==(I<2 ? 1. : .5),"unexpected support");
    auto Healthy=D;
    auto& T=D.Tyres;
    Check(T.Pierce(I),"puncture");
    if (Mode==Fault::Leaking) T.Air[I]=.45;
    if (Mode>=Fault::Torn)
    {
        T.Air[I]=0.;
        Check(T.Carcass[I].Rupture(PosadkaTyres::Failure::Sidewall,3.,.7),"rupture");
    }
    if (Mode>=Fault::Unseated) { T.Bead[I].Shift=Side; T.Bead[I].Arc=std::numbers::pi; }
    if (Mode==Fault::Bare) { T.Belt[I].Damage.fill(1.f); T.Belt[I].Wear=1.; }
    Check(T.Bare(I)==(Mode==Fault::Bare),"wheel setup");
    Healthy.Advance(Keys,Ground,Z0);
    D.Advance(Keys,Ground,Z);
    Check(D.BrakingByPedal==Move.Brake && Healthy.BrakingByPedal==Move.Brake,"pedal mismatch");
    Check(!T.Overturned && !Healthy.Tyres.Overturned && T.Mask==(1u<<I),"unexpected tyre state");
    const double A=std::hypot(D.Vx-Healthy.Vx,D.Vy-Healthy.Vy)/StepTime;
    const double Y=D.YawRate-Healthy.YawRate;
    Check(std::isfinite(A+Y+T.Trip),"nonfinite response");
    if (Loaded && !Move.Turn) Check(Y*Side*(Move.Reverse ? -1.:1.)>0.,"wrong drag direction");
    return {A,std::abs(Y),std::abs(T.Trip)};
}
}

int main(int argc,char** argv)
{
    const bool Report=argc==2 && std::string_view(argv[1])=="--report";
    if (argc!=1 && !Report) return 2;
    int Fail=0,Total=0;
    std::cout<<std::setprecision(12)<<"id,corner,state,trials,miss_effect,extension_effect,max_air_mps2,"
        "max_air_radps,max_air_trip,min_ground_mps2,min_ground_radps\n";
    for (int Id=0;Id<24;++Id) for (int I=0;I<4;++I)
    for (auto Mode:{Fault::Spike,Fault::Leaking,Fault::Torn,Fault::Unseated,Fault::Bare})
    {
        Delta Max{},Min{1.e9,1.e9,0.};
        int Count=0,Bad[2]{};
        for (int Wet:{0,1}) for (bool Limit:{false,true}) for (const auto Move:Inputs)
        {
            const auto Air=Compare(Id,I,Wet,Mode,Move,Limit,false);
            const auto Ground=Compare(Id,I,Wet,Mode,Move,Limit,true);
            Max.Accel=std::max(Max.Accel,Air.Accel);
            Max.Yaw=std::max(Max.Yaw,Air.Yaw);
            Max.Trip=std::max(Max.Trip,Air.Trip);
            Min.Accel=std::min(Min.Accel,Ground.Accel);
            Min.Yaw=std::min(Min.Yaw,Ground.Yaw);
            Check(Ground.Accel>1.e-8 && Ground.Yaw>1.e-10,"loaded damage has no effect");
            Bad[Limit]+=Air.Accel>1.e-9 || Air.Yaw>1.e-11 || Air.Trip>1.e-11;
            ++Count;
        }
        Total+=Count;
        Fail+=Bad[0]+Bad[1];
        std::cout<<Id<<','<<I<<','<<FaultNames[int(Mode)]<<','<<Count<<','<<Bad[0]<<','<<Bad[1]<<','
            <<Max.Accel<<','<<Max.Yaw<<','<<Max.Trip<<','<<Min.Accel<<','<<Min.Yaw<<'\n';
    }
    std::cerr<<"unsupported response "<<Fail<<'/'<<Total<<'\n';
    return (!Report && Fail) || !std::cout;
}
