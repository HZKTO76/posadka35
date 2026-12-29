// Из unreal/ — c++ -std=c++20 -O2 -Wall -Wextra -Wshadow -Werror -pedantic Tests/TyreLanding.cpp -o Saved/TyreLanding
// Saved/TyreLanding > Saved/landing.csv
// Стенд одного колеса. Заданы плоскость и движение ступицы, физика контакта
// и утечки штатная. До исправления сохраняет все строки и возвращает ошибку.
#include "BeadRig.h"
#include <cstdio>

namespace
{
using namespace BeadTest;
using PosadkaTyres::Failure;
enum class History { Jump, AirStart, First, Reset, Seam, Absent };

struct Trial
{
    const char* Name;
    double Speed,Slope,Vz;
    History Past=History::Jump;
};

const Trial Cases[]={
    {"flat",36.,0.,-9.},
    // Та же скорость сближения по нормали 9 м/с, другие скорости по осям.
    {"uphill",36.,.25,9.-9.*std::hypot(1.,.25)},
    {"uphill_reverse",-27.,-.35,9.45-9.*std::hypot(1.,.35)},
    {"downhill",30.,-.11,-3.3-9.*std::hypot(1.,.11)},
    {"before_gate",40.,.18,-.49},
    {"after_gate",40.,.18,-.51},
    {"horizontal",35.,.27,0.},
    {"ascending",34.,.32,1.},
    {"gentle",30.,.08,.4},
    {"tangent",28.,.25,7.},
    {"separating",30.,-.25,-1.},
    {"air_start",35.,.27,0.,History::AirStart},
    {"first_ray",35.,.27,0.,History::First},
    {"reset",35.,.27,0.,History::Reset},
    {"vertical_face",35.,.27,0.,History::Seam},
    {"still_air",35.,.27,0.,History::Absent}
};

// Тот же стенд с заголовками 17cd1ca, где ещё не передавалась нормаль.
template<class Sensor>
void Sample(Sensor& Arch,PosadkaDrive::State& D,int I,double Road,bool Touch,double Spin,
            double Grade,double X,Point Wall,Point Arm,double Nz,double Y=0.)
{
    const auto Trace=[](double,double,double,double,double,double&,double&){ return false; };
    if constexpr (requires { Arch.RoadSample(D,I,Road,Touch,Spin,Grade,X,Y,Wall,Trace,Arm.X,Arm.Y,Nz); })
        Arch.RoadSample(D,I,Road,Touch,Spin,Grade,X,Y,Wall,Trace,Arm.X,Arm.Y,Nz);
    else Arch.RoadSample(D,I,Road,Touch,Spin,Grade,X,Y,Wall,Trace,Arm.X,Arm.Y);
}

// Отдельно от основной таблицы. Прямой вызов датчика для двух зеркальных
// передних колёс ВАЗ-2114. Проверяем переходы между состояниями опоры.
bool Transitions(int Side)
{
    constexpr int Id=PosadkaLineup::Torp;
    Rig R(Id,Side,0,Impact::Stock);
    const int I=R.I;
    auto& D=R.D;
    auto& T=D.Tyres;
    const auto Arm=R.H[I];
    const auto Torn=[&](){ return T.Mask==(1u<<I) && T.Carcass[I].Cause==Failure::BottomOut; };
    const auto Clear=[&](){ return !T.Mask && !T.Carcass[I].Fatigue; };
    bool Ok=true;
    D.Vx=0.;
    // При боковом скольжении без рыскания скорости недостаточно для разрыва.
    // Рыскание в одну сторону ускоряет ступицу на подъёме, в другую замедляет.
    for (int Turn:{-1,0,1})
    {
        R.Arch={};
        T.Restore();
        D.Vy=17.*Side;
        D.YawRate=2.5*Side*Turn;
        const double Nz=1./std::hypot(1.,.4);
        const double Grade=PosadkaTyres::RimDamage::SurfaceRate(0.,-.4*Side*Nz,Nz,
            D.Vx,D.Vy,D.YawRate,Arm.X,Arm.Y);
        const double Lateral=D.Vy+D.YawRate*Arm.X;
        Sample(R.Arch,D,I,-Grade*StepTime,false,0.,Grade,0.,{},Arm,Nz,-Lateral*StepTime);
        Sample(R.Arch,D,I,0.,true,0.,Grade,0.,{},Arm,Nz);
        const bool Pass=std::abs(Grade-.4*Side*Lateral)<1.e-10 && (Turn>0 ? Torn() : !T.Mask);
        std::fprintf(stderr,"side=%d yaw=%.1f normal_mps=%.6f mask=%u pass=%d\n",
                     Side,D.YawRate,Grade*Nz,T.Mask,int(Pass));
        Ok=Ok && Pass;
    }

    R.Arch={};
    T.Restore();
    D.Vy=D.YawRate=0.;
    D.Vz=-12.;
    Sample(R.Arch,D,I,0.,true,0.,0.,0.,{},Arm,1.);
    const bool First=Torn();
    T.Restore();
    Sample(R.Arch,D,I,0.,true,0.,0.,0.,{},Arm,1.);
    const bool Held=Clear(); // Ремонт без нового отрыва не повторяет удар.
    Sample(R.Arch,D,I,0.,false,0.,0.,0.,{},Arm,1.);
    T.Overturned=true;
    Sample(R.Arch,D,I,0.,false,0.,0.,0.,{},Arm,1.);
    T.Restore();
    D.Vx=35.;
    D.Vz=0.;
    // Прежний отрыв не переносится через переворот на восстановленную
    // машину. При следующем настоящем отрыве датчик снова должен сработать.
    const double Nz=1./std::hypot(1.,.27);
    const double Grade=.27*D.Vx;
    Sample(R.Arch,D,I,0.,true,0.,Grade,0.,{},Arm,Nz);
    const bool Upright=Clear();
    Sample(R.Arch,D,I,Grade*StepTime,false,0.,Grade,D.Vx*StepTime,{},Arm,Nz);
    Sample(R.Arch,D,I,Grade*StepTime*2.,true,0.,Grade,D.Vx*StepTime*2.,{},Arm,Nz);
    std::fprintf(stderr,"side=%d first_fall=%d held=%d recovered=%d next_landing=%d\n",
                 Side,int(First),int(Held),int(Upright),int(Torn()));
    return Ok && First && Held && Upright && Torn();
}

struct Result
{
    unsigned Mask=0;
    Failure Cause{};
    double Fatigue=0.,Tear=0.,Angle=0.,FirstAir=0.,Air=0.;
    bool operator==(const Result&) const=default;
};

Result Run(int Id,int I,int Wet,int Hz,const Trial& Test,bool& Passed)
{
    Rig R(Id,I%2 ? 1 : -1,Wet,Impact::Stock);
    auto& D=R.D;
    auto& T=D.Tyres;
    R.Arch={}; // В BeadRig при создании уже опрошена ровная опора.
    T.RimScale=PosadkaLineup::WheelScale(Id);
    D.Vx=Test.Speed;
    const double Nz=1./std::hypot(1.,Test.Slope);
    const auto Arm=R.H[I];
    const double Grade=PosadkaTyres::RimDamage::SurfaceRate(-Test.Slope*Nz,0.,Nz,
        D.Vx,D.Vy,D.YawRate,Arm.X,Arm.Y);
    const double Closing=(Grade-Test.Vz)*Nz;
    const auto Past=Test.Past;
    const bool Landing=Past==History::Jump || Past==History::AirStart;
    constexpr double Spin=.37;
    // Эталон одиночного удара без датчика. Учитывает профиль, массу и ось.
    auto Expected=T;
    if (Landing && Closing>0.)
        Expected.Strike(I,Failure::BottomOut,Closing,Wheelhouse::MassAt(D,I),Wheelhouse::Section(D,I),
                        Spin+Wheelhouse::Down);
    if (Landing && Id==PosadkaLineup::Torp && I<2 && Closing>7.5)
        Check(Expected.Mask==(1u<<I),"2114 front impact must rupture");
    double FirstAir=1.;
    bool PressureOk=true;
    constexpr int LandingTick=2,Duration=32;
    for (int Frame=0;Frame<Duration*Hz/120;++Frame)
        for (int Sub=0;Sub<120/Hz;++Sub)
        {
            const int Tick=Frame*(120/Hz)+Sub-LandingTick;
            if (Tick<0 && (Past==History::First || (Past==History::AirStart && Tick==-2))) continue;
            if (!Tick && Past==History::Reset) R.Arch={};
            const bool Vertical=Tick==-1 && Past==History::Seam;
            const bool Free=Tick==-1 || (Tick>=0 && Past==History::Absent);
            const double Road=Grade*Tick*StepTime;
            D.Vz=Tick==0 ? Test.Vz : Grade;
            PosadkaDrive::Contact P[4]{};
            P[I]={Arm.X,Arm.Y,Road,!Vertical};
            PosadkaDrive::Road Ground(P,0.,0.);
            D.Support(Ground,P,1.,Road+(Free ? .2 : 0.));
            Check(Ground.Touch[I]==!Free,"wrong rig support");
            Sample(R.Arch,D,I,Road,Ground.Touch[I],Spin,Grade,D.Vx*Tick*StepTime,
                   Vertical ? Point{-1.,0.,0.} : Point{},Arm,Nz);
            if (T.Mask) T.Leak(StepTime,D.Forward());
            if (Tick>=0 && Expected.Mask) Expected.Leak(StepTime,D.Forward());
            PressureOk=PressureOk && std::abs(T.Air[I]-Expected.Air[I])<1.e-10;
            if (!Tick) FirstAir=T.Air[I];
        }
    const auto& C=T.Carcass[I];
    const auto& Ref=Expected.Carcass[I];
    const Result Out{T.Mask,C.Cause,C.Fatigue,C.Tear,C.Angle,FirstAir,T.Air[I]};
    const bool Ok=PressureOk && T.Mask==Expected.Mask && C.Cause==Ref.Cause &&
        std::abs(C.Tear-Ref.Tear)<1.e-10 && std::abs(C.Angle-Ref.Angle)<1.e-10 &&
        std::abs(C.Fatigue-Ref.Fatigue)<1.e-10 &&
        (T.Mask ? FirstAir<1. && T.Air[I]==0. : FirstAir==1.);
    Passed=Passed && Ok;
    std::printf("%d,%s,%d,%d,%d,%s,%.6f,%.6f,%.9f,%.9f,%.9f,%u,%u,%d,%.9f,%.9f,%.9f,%.9f,%.9f,%d\n",
        Id,D.Spec.Type,I,Wet,Hz,Test.Name,D.Vx,Test.Slope,Test.Vz,Grade,Closing,Expected.Mask,T.Mask,
        int(C.Cause),C.Fatigue,C.Tear,C.Angle,FirstAir,T.Air[I],int(Ok));
    return Out;
}
}

int main()
try
{
    std::puts("variant,car,corner,wet,hz,trial,vx_mps,slope,vz_mps,grade_mps,normal_mps,expected_mask,"
              "mask,cause,fatigue,tear,angle_rad,first_air,final_air,pass");
    int Failures=0,Total=0;
    for (int Id=0;Id<PosadkaLineup::Count;++Id)
        for (int I=0;I<4;++I) for (int Wet:{0,1}) for (const auto& Test:Cases)
        {
            Result Reference;
            for (int Hz:{120,60,30})
            {
                bool Pass=true;
                const auto Out=Run(Id,I,Wet,Hz,Test,Pass);
                if (Hz==120) Reference=Out;
                Check(Out==Reference,"frame-dependent landing");
                Failures+=!Pass;
                ++Total;
            }
        }
    std::fprintf(stderr,"TyreLanding: %d/%d failed\n",Failures,Total);
    const bool Left=Transitions(-1);
    const bool Right=Transitions(1);
    return Failures || !Left || !Right ? 1 : 0;
}
catch (const std::exception& Error)
{
    std::fprintf(stderr,"%s\n",Error.what());
    return 2;
}
