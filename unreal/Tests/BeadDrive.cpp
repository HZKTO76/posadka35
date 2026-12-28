// Из unreal/ — c++ -std=c++20 -O3 -Wall -Wextra -Werror -Wshadow -pedantic Tests/BeadDrive.cpp -o BeadDrive
// ./BeadDrive [variant] [--trace] > bead.csv
// Правый и левый передний угол. Ровная опора, штатная подвеска, без педали газа.
// В --trace пишем только опорный прогон 120 Гц. Сравнение идёт на каждом подшаге.
// side ±1 указывает борт. turn 0 — торможение, ±1 — мягкий манёвр,
// ±2 — полный выворот, плюс направо. Знак Shift дан в осях ступицы.
// full_s — первый выход Shift на упор, circle_s — сход по всей окружности.
// Нулевое время события означает, что оно не наступило.
// 0–0,5 с — накат от 75 км/ч. Проба длится 6 с, команда выбирается по turn.
//  0 — с 0,5 с однократные нажатия тормоза по одному шагу. Доля растёт до 80%
//      к 1,5 с. Отпускание при продольной скорости не выше 0,1 м/с.
// ±1 — с 0,5 до 2 с полуволна синуса амплитудой 10%, затем руль отпущен.
// ±2 — с 0,5 до 1,75 с полный сигнал, затем руль отпущен.
// В --trace t указывает конец шага, steer — фактический угол после фильтра.
// Кромка kerb действует первый шаг. Удар sidewall и прокол spike — при t=0.
#include "BeadRig.h"
#include <iomanip>
#include <iostream>
#include <vector>

namespace
{
using namespace BeadTest;
using State=std::array<double,22>;
struct Summary
{
    double PeakShift=0.,PeakSlip=0.,PeakG=0.,PeakLoad=0.,Rate=0.;
    double Start=0.,AtSpeed=0.,AtSlip=0.,AtAir=0.,Half=0.,Full=0.,Stop=0.,Circle=0.,FullSpeed=0.;
    int Contacts=0;
};

using Reflected=std::array<double,8>;
void Drive(int Id,int Side,int Wet,Impact Hit,int Turn,int Hz,std::vector<State>& Ref,
           std::vector<Reflected>& Mirror,bool Trace)
{
    Rig R(Id,Side,Wet,Hit);
    const auto& D=R.D;
    const auto& T=D.Tyres;
    const auto& B=T.Bead[R.I];
    const auto Cause=Hit==Impact::Sidewall ? PosadkaTyres::Failure::Sidewall :
        Hit==Impact::Kerb ? PosadkaTyres::Failure::BottomOut : PosadkaTyres::Failure::None;
    const auto Prefix=[&](){
        std::cout<<Id<<','<<D.Spec.Type<<','<<Names[int(Hit)]<<','<<Side<<','<<Turn<<','<<Wet<<','<<Hz<<','
                 <<T.Flange(R.I)<<',';
    };
    Summary M;
    double Left=0.;
    int Tick=0;
    for (int Frame=0;Frame<Seconds*Hz;++Frame)
    {
        Left+=float(1./Hz);
        while (Left>=StepTime)
        {
            const double Last=B.Shift,Arc=B.Arc,Pressure=T.Air[R.I];
            R.Step(Tick,Turn,Hit);
            Left-=StepTime;
            const double Speed=std::hypot(D.Vx,D.Vy)*3.6;
            const double Air=T.Air[R.I],A=std::abs(B.Shift);
            const State S={R.X,R.Y,R.Z,Speed,D.Yaw,D.YawRate,D.Steer,R.Slip,R.Ay,R.Load,Air,T.Collapse(R.I),
                R.Travel[R.I],R.Spin[R.I],D.BodyRoll,B.Shift,B.Angle,B.Arc,double(T.Mask),double(T.Overturned),
                T.Carcass[R.I].Fatigue,T.Carcass[R.I].Tear};
            for (double V:S) Check(std::isfinite(V),"nonfinite state");
            if (Hz==120)
            {
                Ref.at(Tick)=S;
                const Reflected Pair={Speed,R.Y*Side,D.Yaw*Side,R.Slip*Side,B.Shift*Side,B.Arc,Air,R.Load};
                if (Side<0) Mirror.at(Tick)=Pair;
                else for (std::size_t K=0;K<Pair.size();++K)
                    Check(std::abs(Pair[K]-Mirror.at(Tick)[K])<1.e-8,"asymmetric response");
            }
            Check(S==Ref.at(Tick),"frame-dependent result");
            const double Time=++Tick*StepTime;
            Check(A<=1. && B.Arc>=Arc && B.Arc<=std::numbers::pi,"invalid bead arc");
            Check(A>=std::abs(Last) && B.Shift*Last>=0.,"bead reset without repair");
            Check(Air>=0. && Air<=Pressure,"invalid pressure history");
            if (Tick==1) Check(T.Carcass[R.I].Cause==Cause,"wrong initial failure");
            Check(T.Mask==(Hit==Impact::Stock ? 0u : 1u<<R.I),"wrong tyre");
            for (int K=0;K<4;++K)
                if (!(T.Mask&(1u<<K))) Check(T.Bead[K].Shift==0.,"undamaged bead shifted");
            if (A>std::abs(M.PeakShift)) M.PeakShift=B.Shift;
            if (std::abs(R.Slip)>std::abs(M.PeakSlip)) M.PeakSlip=R.Slip;
            M.PeakG=std::max(M.PeakG,std::abs(R.Ay));
            M.PeakLoad=std::max(M.PeakLoad,R.Load);
            M.Rate=std::max(M.Rate,std::abs(B.Shift-Last)/StepTime);
            M.Contacts+=int(R.Supported);
            if (!M.Start && A>0.)
            {
                Check(R.Slip*B.Shift>0. && R.Load>0.,"wrong bead side or no road load");
                M.Start=Time;
                M.AtSpeed=Speed;
                M.AtSlip=R.Slip;
                M.AtAir=Air;
            }
            if (!M.Half && A>=.5) M.Half=Time;
            if (!M.Full && A>=1.) { M.Full=Time; M.FullSpeed=Speed; }
            if (!M.Circle && B.Arc>=std::numbers::pi) M.Circle=Time;
            if (!M.Stop && Speed<.5) M.Stop=Time;
            if (Trace && Hz==120)
            {
                Prefix();
                std::cout<<Time;
                for (double V:S) std::cout<<','<<V;
                std::cout<<'\n';
            }
        }
    }
    Check(Tick==Steps,"clock mismatch");
    if (!Trace)
    {
        Prefix();
        std::cout<<M.PeakShift<<','<<M.Start<<','<<M.Half<<','<<M.Full<<','<<M.AtSpeed<<','<<M.AtSlip<<','
            <<M.AtAir<<','<<M.Rate<<','<<M.PeakSlip<<','<<M.PeakG<<','<<M.PeakLoad<<','<<M.Contacts<<','
            <<B.Shift<<','<<B.Arc<<','<<B.Angle<<','<<T.Air[R.I]<<','<<int(T.Carcass[R.I].Cause)<<','
            <<T.Overturned<<','<<M.Stop<<','<<R.X<<','<<R.Y<<','<<D.Yaw<<','<<std::hypot(D.Vx,D.Vy)*3.6
            <<','<<M.FullSpeed<<','<<M.Circle<<'\n';
    }
}
}

int main(int argc,char** argv)
try
{
    const bool Trace=argc>=2 && std::string(argv[argc-1])=="--trace";
    const int Args=argc-int(Trace);
    if (Args>2) return 2;
    const int First=Args==2 ? std::stoi(argv[1]) : 0;
    if (First<0 || First>=PosadkaLineup::Count) return 2;
    std::cout<<std::setprecision(10)<<"variant,car,hit,side,turn,wet,hz,flange_cm,";
    if (Trace) std::cout<<"t,x,y,z,kmh,yaw,yaw_rate,steer,slip_mps,ay_g,load_n,air,collapse,travel_cm,spin,roll,"
        "shift,angle,arc,mask,overturned,fatigue,tear\n";
    else std::cout<<"peak_shift,start_s,half_s,full_s,event_kmh,event_slip_mps,event_air,max_rate_s,peak_slip_mps,"
        "peak_g,peak_load_n,contacts,shift,arc,angle,air,cause,overturned,stop_s,x,y,yaw,kmh,full_kmh,circle_s\n";
    std::vector<State> Ref(Steps);
    std::vector<Reflected> Mirror(Steps);
    for (int Id=First;Id<(Args==2 ? First+1 : PosadkaLineup::Count);++Id)
        for (Impact Hit:{Impact::Stock,Impact::Sidewall,Impact::Kerb,Impact::Spike})
            for (int Turn:{0,-1,1,-2,2}) for (int Wet:{0,1})
                for (int Side:{-1,1}) for (int Hz:{120,60,30})
                    Drive(Id,Side,Wet,Hit,Turn*Side,Hz,Ref,Mirror,Trace);
    return std::cout.flush() ? 0 : 2;
}
catch(const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 1;
}
