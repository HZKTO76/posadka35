// Из unreal/ — c++ -std=c++20 -O2 Tests/BandDrive.cpp -o Saved/BandDrive
// Saved/BandDrive > Saved/drive.csv
// Переднее колесо штатной 2114. Скорость вдоль дороги 75 км/ч,
// поперёк боковины 12 м/с. Только отклик шины, без импульса шасси.
// Через 0,5 с наката продолжаем прямо, тормозим или поворачиваем
// на 1,25 с в сторону удара либо от него. Педаль и руль как в BeadDrive.
// stop_s и stop_m считаем от удара до первых < 0,5 км/ч (0 при отсутствии).
// path_m — вся длина траектории за 6 с, независимо от остановки.
#include "BeadRig.h"
#include <iomanip>
#include <iostream>
#include <vector>

namespace
{
using namespace BeadTest;
constexpr int Model=PosadkaLineup::Torp;
enum class Case { Centre, Miss, Edge, Repeat };
constexpr const char* Label[]={"centre","miss","edge","repeat"};
constexpr const char* Manoeuvre[]={"coast","brake","toward","away"};
using Sample=std::array<double,23>;
using Trace=std::vector<Sample>;
struct Result { double StopM,Speed,Drift,Load; };

void Strike(Rig& R,int Side,Case Test)
{
    const bool Expected=Test==Case::Edge || Test==Case::Repeat;
    const double Width=.01*R.Arch.Wheel[R.I].Width;
    const double Gap=Test==Case::Miss ? .10 : .02;
    const Point Site=R.H[R.I]+Point{0.,Side*Width,R.D.Spec.WheelRadius+Gap};
    const double Half=Test==Case::Centre ? 0. : .09;
    const auto& T=R.D.Tyres;
    for (int K=0;K<4;++K)
    {
        const bool Broke=Wheelhouse::StrikeAt(R.D,K,R.H[K],Site,{0.,-double(Side),0.},
            R.Arch.Wheel[K].Width*.01,12.,.18,R.Spin[K],0.,Half);
        Check(Broke==(Expected && K==R.I),"band hit wrong wheel");
    }
    const auto& Cord=T.Carcass[R.I];
    Check(T.Air[R.I]==1. && (Cord.Tear>0.)==Expected,"instant pressure loss or wrong tear");
    Check(Cord.Cause==(Expected ? PosadkaTyres::Failure::Sidewall : PosadkaTyres::Failure::None),"wrong cause");
}

// После ремонта переносим сами шины на заново выставленное шасси.
// «Центр» и «мимо» должны дать одинаковую траекторию, как и два наезда.
Result Run(int Side,int Wet,int Input,int Hz,Case Test,PosadkaTyres::Damage& Repaired,Trace& Reference)
{
    Rig R(Model,Side,Wet,Impact::Stock);
    if (Test==Case::Repeat) R.D.Tyres=Repaired;
    Strike(R,Side,Test);
    const bool Hit=Test==Case::Edge || Test==Case::Repeat;
    auto& T=R.D.Tyres;
    const auto& D=R.D;
    const int I=R.I;
    const double Tear=T.Carcass[I].Tear;
    double Left=0.,Flat=0.,Stop=0.,StopM=0.,Load=0.,Roll=0.,AtTwo=0.,Path=0.;
    int Tick=0;
    for (int Frame=0;Frame<Seconds*Hz;++Frame)
    {
        Left+=float(1./Hz);
        while (Left>=StepTime)
        {
            const double Before=T.Air[I];
            const int Turn=Input==1 ? 0 : (Input==2 ? 2 : -2)*Side;
            R.OnRoad(Input ? R.Input(Tick,Turn) : PosadkaDrive::Controls{},0.);
            Left-=StepTime;
            const double Speed=std::hypot(D.Vx,D.Vy),Time=(Tick+1)*StepTime;
            const auto& B=T.Bead[I];
            const double Grip=T.Grip(I,D.Wetness);
            const Sample State={R.X,R.Y,R.Z,D.Vx,D.Vy,D.Yaw,D.YawRate,D.Steer,D.BodyRoll,
                R.Slip,R.Ay,R.Load,R.Spin[I],T.Air[I],Grip,T.Collapse(I),B.Shift,B.Arc,T.Carcass[I].Tear,
                T.Carcass[I].Angle,T.Angle,double(T.Overturned),double(T.Mask)};
            for (double V:State) Check(std::isfinite(V),"nonfinite state");
            if (Hz==120 && (Test==Case::Centre || Test==Case::Edge)) Reference.at(Tick)=State;
            else Check(Reference.at(Tick)==State,"different hz, miss, or repaired replay");
            Check(T.Mask==(Hit ? 1u<<I : 0u),"unexpected second failure");
            Check(T.Air[I]<=Before && T.Air[I]>=0. && Grip>=0. && Grip<=1.,"pressure or grip");
            for (int K=0;K<4;++K)
                if (!Hit || K!=I) Check(T.Air[K]==1. && !T.Yielding(K),"unstruck tyre damaged");
            if (!Flat && !T.Air[I]) Flat=Time;
            Path+=Speed*StepTime;
            if (!Stop && Speed*3.6<.5) { Stop=Time; StopM=Path; }
            if (Tick==239) AtTwo=Speed*3.6;
            Load=std::max(Load,R.Load);
            Roll=std::max(Roll,std::abs(T.Angle));
            ++Tick;
        }
    }
    Check(Tick==Steps && (Flat>0.)==Hit,"clock or pressure");
    Check((T.Grip(I,D.Wetness)<1.)==Hit,"grip unaffected");
    Check(Input>=2 || !T.Overturned,"unexpected rollover");
    std::cout<<Label[int(Test)]<<','<<Manoeuvre[Input]<<','<<Side<<','<<Wet<<','<<Hz<<','<<Tear<<','
             <<Flat<<','<<T.Air[I]<<','<<T.Grip(I,D.Wetness)<<','<<AtTwo<<','<<std::hypot(D.Vx,D.Vy)*3.6
             <<','<<Stop<<','<<StopM<<','<<Path<<','<<R.X<<','<<R.Y<<','<<Load<<','<<Roll<<','<<T.Overturned<<'\n';
    if (Test==Case::Edge)
    {
        Repaired=T;
        Repaired.Restore();
        Check(!Repaired.Damaged() && !Repaired.NeedsStep() && Repaired.Air[I]==1. &&
              Repaired.Flange(I)==T.Flange(I),"repair did not restore wheel");
    }
    return {StopM,AtTwo,R.Y*Side,Load};
}
}

int main()
{
    std::cout<<std::setprecision(10)
        <<"case,manoeuvre,side,wet,hz,tear,flat_s,air,grip,kmh_2s,kmh_end,stop_s,stop_m,path_m,x_m,y_m,peak_load_n,"
          "peak_tip_rad,overturned\n";
    Trace Reference(Steps);
    double DryStop=0.;
    for (int Side:{-1,1}) for (int Wet:{0,1})
    {
        double InsideLoad=0.;
        for (int Input=0;Input<4;++Input)
        {
            PosadkaTyres::Damage Repaired;
            Result Base{},Hit{};
            for (auto Test:{Case::Centre,Case::Miss,Case::Edge,Case::Repeat})
                for (int Hz:{120,60,30})
                {
                    const auto S=Run(Side,Wet,Input,Hz,Test,Repaired,Reference);
                    if (Test==Case::Centre) Base=S;
                    if (Test==Case::Edge) Hit=S;
                }
            if (Input==0) Check(Hit.Speed<Base.Speed && Hit.Drift>0.,"no drag or wrong yaw");
            if (Input==1)
            {
                Check(Base.StopM>0. && Hit.StopM>Base.StopM,"braking distance");
                if (!Wet) DryStop=Hit.StopM;
                else Check(Hit.StopM>DryStop,"wet braking");
            }
            if (Input==2) InsideLoad=Hit.Load;
            if (Input==3) Check(Hit.Load>InsideLoad,"no lateral transfer");
        }
    }
}
