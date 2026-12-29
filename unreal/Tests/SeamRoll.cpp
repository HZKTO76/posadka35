// Из unreal/ — c++ -std=c++20 -O2 -Wall -Wextra -Wshadow -Werror -pedantic Tests/SeamRoll.cpp -o Saved/SeamRoll
// Saved/SeamRoll > Saved/roll.csv
// ВАЗ-2114, накат с 75 км/ч. Прокол одной передней шины до первого шага.
// Для материала сохраняем угол ступицы в радианах и осадку до масштабирования.
#include "BeadRig.h"
#include "../Source/Posadka35/PosadkaTyreSeat.h"
#include <iomanip>
#include <iostream>

namespace
{
using namespace BeadTest;
constexpr int Duration=3,Count=120*Duration;
using State=std::array<double,21>;
using Trace=std::array<State,Count>;

void Coast(int Side,int Wet,int Hz,Trace& Reference)
{
    Rig R(PosadkaLineup::Torp,Side,Wet,Impact::Spike);
    const auto& D=R.D;
    const auto& T=D.Tyres;
    const int I=R.I;
    Check(D.Vx==EntrySpeed && T.Air[I]==1. && D.Wetness==Wet,"invalid entry");
    double Left=0.;
    int Tick=0,Empty=0;
    for (int Frame=0;Frame<Duration*Hz;++Frame)
    {
        Left+=float(1./Hz);
        while (Left>=StepTime)
        {
            const double Last=T.Air[I];
            R.OnRoad({},0.);
            Left-=StepTime;
            Check(!T.Overturned && T.Mask==(1u<<I),"unexpected damage");
            for (int K=0;K<4;++K)
            {
                Check(K==I || T.Air[K]==1.,"pressure lost at adjacent wheel");
                Check(!T.Carcass[K].Widest() && !T.Bead[K].Shift,"sidewall tear or bead shift");
            }
            Check(T.Air[I]>=0. && T.Air[I]<=Last,"invalid pressure history");
            const State S={T.Air[I],PosadkaTyres::MaterialDrop(T,I),R.Spin[I],std::hypot(D.Vx,D.Vy)*3.6,R.X,R.Y,
                R.Z,D.Vx,D.Vy,D.Yaw,D.YawRate,D.Pitch,D.Roll,D.BodyRoll,R.Slip,R.Ay,R.Load,R.Travel[I],
                T.Collapse(I),T.Carcass[I].Fatigue,double(R.Supported)};
            for (double V:S) Check(std::isfinite(V),"nonfinite physics");
            if (Hz==120) Reference.at(Tick)=S;
            else Check(Reference.at(Tick)==S,"frame-dependent result");
            ++Tick;
            if (!Empty && T.Air[I]==0.) Empty=Tick;
        }
    }
    Check(Tick==Count && Empty>0 && T.Air[I]==0. && D.Vx>0.,"incomplete coast");
    if (Hz==120)
        std::cerr<<"side="<<Side<<" wet="<<Wet<<" zero_pressure_tick="<<Empty
                 <<" final_kmh="<<Reference.back()[3]<<" travel_m="<<R.X<<'\n';
}
}

int main()
try
{
    std::cout<<std::setprecision(17)<<"side,wet,tick,pressure,drop_cm,spin_rad,speed_kmh,x_m,y_m\n";
    for (int Side:{-1,1}) for (int Wet:{0,1})
    {
        Trace Reference{};
        for (int Hz:{120,60,30}) Coast(Side,Wet,Hz,Reference);
        for (int Tick=0;Tick<Count;++Tick)
        {
            std::cout<<Side<<','<<Wet<<','<<Tick+1;
            for (int I=0;I<6;++I) std::cout<<','<<Reference[Tick][I];
            std::cout<<'\n';
        }
    }
    std::cerr<<"30/60/120 Hz matched at every 120 Hz step, rows="<<4*Count<<'\n';
    return std::cout.flush() ? 0 : 2;
}
catch(const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 1;
}
