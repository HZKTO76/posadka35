// Из unreal/ — c++ -std=c++20 -O3 -Wall -Wextra -Wshadow -Werror -pedantic Tests/TyreLoad.cpp -o TyreLoad
// ./TyreLoad [variant] > load.csv
// Стенд задаёт скорость ролика и эквивалентную массу над выбранным колесом.
// Остальные три колеса вращаются без нагрузки. Давление 70% задаётся
// в герметичной шине. Нет ударов, проколов, тяги, тормоза или зажатия арки.
#include "BeadRig.h"
#include <cstdio>
#include <string>

namespace
{
using namespace BeadTest;
using PosadkaTyres::Failure;
constexpr double Tau=2.*std::numbers::pi;

enum class Trial { Nominal,Low,Parked,Double,Soft,Slow,Unload,Resume,Reverse,ReverseSoft };
constexpr const char* LoadCases[]={"nominal","nominal_low","parked","double","double_low","slow","unload","resume","reverse","reverse_low"};
struct Result
{
    int Tick=0,Idle=0;
    double Loaded=0.,Fatigue=0.,Angle=0.;
    bool operator==(const Result&) const = default;
};

Result Run(int Id,int K,Trial Case,int Hz)
{
    Rig R(Id,K%2 ? 1 : -1,0,Impact::Stock);
    auto& D=R.D;
    auto& T=D.Tyres;
    T.RimScale=PosadkaLineup::WheelScale(Id);
    const auto& C=T.Carcass[K];
    auto& W=R.Arch.Wheel[K];
    const double Radius=D.Spec.WheelRadius;
    const double Rating=std::clamp(4600.*(Radius/.285)*(Radius/.285)*(W.Width/8.9),3300.,7300.);
    const bool Reverse=Case==Trial::Reverse || Case==Trial::ReverseSoft;
    const double Speed=Case==Trial::Parked ? 0. : Case==Trial::Slow ? 10. : Reverse ? -20. : 20.;
    const double Pressure=Case==Trial::Low || Case==Trial::Soft || Case==Trial::ReverseSoft ? .70 : 1.;
    const bool Nominal=Case==Trial::Nominal || Case==Trial::Low;
    const bool FailureExpected=!Nominal && Case!=Trial::Parked && Case!=Trial::Unload;
    const double Force=(Nominal ? 1. : 2.)*Rating;
    const double Bias=K<2 ? D.StaticBias() : 1.-D.StaticBias();
    const double Equivalent=2.*Force/(PosadkaDrive::Gravity*Bias);
    D.Vx=Speed;
    T.Air[K]=Pressure;
    // Две фазы у стыка ±π проверяют привязку к материалу при реверсе.
    const double Initial=K<2 ? 0. : Wheelhouse::Down+(K==2 ? .01 : -.01);
    R.Spin[K]=Initial;
    const double Sweep=Speed*StepTime/(Radius*(1.-T.Collapse(K)));
    PosadkaDrive::Contact P[4]{};
    bool Touch[4]{};
    for (int I=0;I<4;++I) P[I]={R.H[I].X,R.H[I].Y,0.,I==K};
    int Tick=0,Idle=0;
    double Turns=0.,Loaded=0.,Left=0.,Phase=0.;
    const int Duration=FailureExpected ? 150 : 60;
    for (int Frame=0;Frame<Duration*Hz && !T.Mask;++Frame)
    {
        Left+=float(1./Hz);
        while (Left>=StepTime && !T.Mask)
        {
            Left-=StepTime;
            ++Tick;
            // Через 150 оборотов снимаем избыточный груз до номинала
            // или полностью убираем опору на 100 оборотов и нагружаем снова.
            const bool Reduced=Case==Trial::Unload && Turns>=150.;
            const bool Lift=Case==Trial::Resume && Turns>=150. && Turns<250.;
            Touch[K]=P[K].Hit=!Lift;
            D.Spec.Kg=Reduced ? .5*Equivalent : Equivalent;
            const double Previous=C.Fatigue;
            Phase=R.Spin[K]+Wheelhouse::Down;
            R.Arch.Step(D,P,Touch,R.Travel,R.Spin,false);
            Check(W.Force==0. && W.Pinch==0. && !W.RimImpulse && D.Vx==Speed,"spurious drag or impact");
            Check(C.Fatigue>=Previous && C.Fatigue<=1. && T.Air[K]==Pressure,"invalid fatigue or sealed pressure");
            if (Reduced || Lift || Speed==0.)
            {
                Check(C.Fatigue==Previous,"fatigue grew without loaded cycles");
                ++Idle;
            }
            for (int I=0;I<4;++I)
            {
                const double Rotation=I==K ? Sweep : D.HubSpeed(P[I],P[I].Y,0.)*StepTime;
                R.Spin[I]=std::remainder(R.Spin[I]+Rotation,Tau);
                if (I==K)
                {
                    Turns+=std::abs(Sweep)/Tau;
                    if (!Lift && !Reduced) Loaded+=std::abs(Sweep)/Tau;
                }
                else Check(T.Carcass[I].Fatigue==0. && T.Air[I]==1.,"neighbouring tyre worn");
            }
            if (T.Mask)
                Check(T.Mask==(1u<<K) && C.Cause==Failure::Overload && C.Tear>0.,"wrong rupture cause");
        }
    }
    Check(bool(T.Mask)==FailureExpected && (T.Mask || Tick==120*Duration),"unexpected rupture time");
    // Интеграл при постоянном давлении и нагрузке. Последний шаг
    // соответствует пересечению порога, не целому обороту.
    const double Ratio=(Nominal ? 1. : 2.)/(.43+.57*Pressure)-1.;
    const double Expected=Loaded*Ratio*Ratio*Ratio/450.;
    Check(std::abs(C.Fatigue-std::min(1.,Expected))<1.e-10,"fatigue does not follow rolling distance");
    if (Case==Trial::Unload || Case==Trial::Resume)
        Check(Idle>0 && C.Fatigue>0.,"missing unloading interval");
    int Leak=0;
    double Target=0.,Error=0.;
    if (T.Mask)
    {
        Check(Expected>=1. && (Loaded-Loaded/(Tick-Idle))*Ratio*Ratio*Ratio<450.,"wrong threshold crossing");
        // Число оборотов в интеграле усталости не зависит от разбиения
        // на подшаги. Пауза добавляет поворот, но не расход запаса корда.
        const double Limit=450./(Ratio*Ratio*Ratio);
        Target=std::remainder(Initial+Wheelhouse::Down+std::copysign(Tau*Limit,Speed)+Idle*Sweep,Tau);
        Error=std::abs(std::remainder(C.Angle-Target,Tau));
        const double Local=std::remainder(C.Angle-Phase,Tau);
        Check(Local*Sweep>=-1.e-9 && std::abs(Local)<=std::abs(Sweep)+1.e-9,"rupture outside swept angle");
        Check(Error<1.e-7,"incorrect interpolated rupture angle");
        while (T.Leaking() && Leak<120) { T.Leak(StepTime,Speed); ++Leak; }
        Check(Leak>0 && !T.Leaking() && T.Air[K]==0.,"rupture did not vent");
    }
    std::printf("%d,%s,%d,%s,%d,%.3f,%.3f,%.8f,%.8f,%.8f,%d,%d,%.9f,%.9f,%.9f,%.9f,%.12g,%u,%.9f,%.15g,%.15g,%.12g,%d\n",
        Id,D.Spec.Type,K,LoadCases[int(Case)],Hz,Speed,Pressure,Rating,Force,Equivalent,Tick,Idle,Tick*StepTime,
        Turns,Loaded,Tick*StepTime*std::abs(Speed),C.Fatigue,T.Mask,C.Tear,C.Angle,Target,Error,Leak);
    return {Tick,Idle,Loaded,C.Fatigue,C.Angle};
}
}

int main(int argc,char** argv)
try
{
    if (argc>2) return 2;
    const int First=argc==2 ? std::stoi(argv[1]) : 0;
    if (First<0 || First>=PosadkaLineup::Count) return 2;
    std::puts("variant,car,corner,test,hz,speed_mps,pressure,rating_n,initial_force_n,fixture_kg,tick,pause_ticks,"
              "elapsed_s,turns,loaded_turns,distance_m,fatigue,mask,tear,angle_rad,target_rad,error_rad,vent_ticks");
    for (int Id=First;Id<(argc==2 ? First+1 : PosadkaLineup::Count);++Id) for (int K=0;K<4;++K)
    {
        Result A[std::size(LoadCases)]{};
        for (int N=0;N<int(std::size(LoadCases));++N)
        {
            A[N]=Run(Id,K,Trial(N),120);
            for (int Hz:{60,30}) Check(Run(Id,K,Trial(N),Hz)==A[N],"frame-dependent load failure");
        }
        const auto Tick=[&](Trial C){return A[int(C)].Tick;};
        const auto& Resume=A[int(Trial::Resume)];
        Check(Tick(Trial::Soft)<Tick(Trial::Double),"underinflation did not affect life");
        Check(std::abs(Tick(Trial::Slow)-2*Tick(Trial::Double))<=1,"wrong speed dependence");
        Check(Tick(Trial::Reverse)==Tick(Trial::Double) && Tick(Trial::ReverseSoft)==Tick(Trial::Soft),
              "reversing changed cycle life");
        Check(Resume.Tick-Resume.Idle==Tick(Trial::Double),"unloading changed cycle life");
    }
    return std::fflush(stdout)==0 ? 0 : 2;
}
catch (const std::exception& E)
{
    std::fprintf(stderr,"%s\n",E.what());
    return 1;
}
