// Из unreal/ — c++ -std=c++20 -O3 -Wall -Wextra -Werror -Wshadow -pedantic Tests/BareDrive.cpp -o Saved/Bare/drive/BareDrive
// Saved/Bare/drive/BareDrive > Saved/Bare/drive/drive.csv
// Saved/Bare/drive/BareDrive --trace [--wet] > Saved/Bare/drive/trace.csv
// В --trace на каждом шаге выводится переднее правое колесо 2114.
// hub_z_cm — статическая высота над дорогой без крена. У материалов
// остаются 4 мм ниже нуля. Для осмотра с полом −.4 см см. stand_z_cm.
// Координаты траектории и скорости берутся из движения шасси.
#include "BeadRig.h"
#include "../Source/Posadka35/PosadkaTyreSeat.h"
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <string_view>
#include <vector>

namespace
{
using namespace BeadTest;
constexpr int Rate=120;

// ВАЗ-2114, вход 75 км/ч, резкий левый поворот из BeadDrive и тяга на выходе.
void Trace(bool Wet)
{
    constexpr int I=1;
    Rig R(3,1,Wet,Impact::Sidewall);
    const auto& D=R.D;
    const auto& T=D.Tyres;
    std::cout<<"stage,tick,time_s,pressure,grip,drop_cm,hub_z_cm,tear,tear_angle_rad,flange_cm,bead_shift,"
        "bead_angle_rad,bead_half_arc_rad,spin,kmh,rim_cm,rim_angle,rim_arc,impulse_ns,work_j,wear,bare,"
        "path_m,x_m,y_m,yaw_rad,roll_radius_m,load_n,slip_mps,wet,stand_z_cm,metal_slip_mps\n";
    double Path=0.;
    const auto Write=[&](const Rig& Frame,const char* Stage,int Tick)
    {
        const auto& Car=Frame.D;
        const auto& Tyre=Car.Tyres;
        const auto& Patch=Frame.Arch.Wheel[I];
        const auto& B=Tyre.Bead[I];
        const auto& C=Tyre.Carcass[I];
        const double Drop=PosadkaTyres::MaterialDrop(Tyre,I);
        const double Z=Tyre.Bare(I) ? Tyre.Flange(I) : 28.08+PosadkaTyres::StandTravel(Car,Drop,0.);
        std::cout<<Stage<<','<<Tick<<','<<Tick*StepTime<<','<<Tyre.Air[I]<<','<<Tyre.Grip(I,Car.Wetness)
            <<','<<Drop<<','<<Z<<','<<C.Tear<<','<<C.Angle<<','<<Tyre.Flange(I)<<','<<B.Shift<<','<<B.Angle
            <<','<<B.Arc<<','<<Frame.Spin[I]<<','<<std::hypot(Car.Vx,Car.Vy)*3.6<<','<<Tyre.DentCM(I)
            <<','<<Tyre.Rims[I].Angle<<','<<Tyre.Rims[I].Arc<<','<<Patch.RimImpulse<<','<<Patch.RimWork
            <<','<<Tyre.Belt[I].Wear<<','<<Tyre.Bare(I)<<','<<Path<<','<<Frame.X<<','<<Frame.Y<<','<<Car.Yaw
            <<','<<Tyre.RollingRadius(I,Car.Spec.WheelRadius)<<','<<Frame.Load<<','<<Frame.Slip<<','<<Wet<<','<<(Tyre.Bare(I) ? Z-.4 : Z)<<','<<Patch.MetalSlip<<'\n';
    };
    Write(Rig(3,1,Wet,Impact::Stock),"stock",0);
    int Release=0;
    for (int Tick=1;Tick<=60*Rate;++Tick)
    {
        auto Keys=R.Input(Tick-1,-2);
        if (Tick>2*Rate && D.Forward()<15.) Keys.Throttle=1.;
        R.OnRoad(Keys,0.);
        Path+=std::hypot(D.Vx,D.Vy)*StepTime;
        if (!Release && T.Bare(I)) Release=Tick;
        const char* Stage=Release ? (Tick==Release ? "release" : "bare") :
            T.Bead[I].Loss()>0. ? "bead" : T.Air[I]==0. ? "flat" : "rupture";
        Write(R,Stage,Tick);
        if (Release && Tick==Release+Rate) return;
    }
    Check(false,"no separation during the 2114 reference run");
}

// 65 км/ч, торможение с переносом нагрузки на внешнее переднее
// колесо. После манёвра водитель поддерживает 54 км/ч педалью газа.
// Даже в паузе и при повторном трогании скорость задаёт только шасси.
enum class Mode { Stock,Spike,Straight,Brief,Stop,Resume,Drive };
constexpr const char* Cases[]={"stock","spike","straight","brief","stop","resume","drive"};
constexpr int Duration[]={25,25,25,6,15,60,45};
struct Sample
{
    std::array<double,22> State;
    std::array<float,PosadkaTyres::TreadBelt::Count> Damage;
    bool operator==(const Sample&) const=default;
};

void Drive(int Id,int Side,int Wet,Mode Trial,int Hz,std::vector<Sample>& Ref)
{
    const bool Park=Trial==Mode::Stop || Trial==Mode::Resume;
    const bool Manoeuvre=Trial>=Mode::Brief;
    const bool ExpectBare=Trial==Mode::Drive || Trial==Mode::Resume;
    const auto Hit=Trial==Mode::Stock ? Impact::Stock : Trial==Mode::Spike ? Impact::Spike : Impact::Sidewall;
    Rig R(Id,Side,Wet,Hit);
    auto& D=R.D;
    auto& T=D.Tyres;
    const int I=R.I;
    const auto& Belt=T.Belt[I];
    const auto& Bead=T.Bead[I];
    const auto& Cord=T.Carcass[I];
    D.Vx=65./3.6;
    T.RimScale=PosadkaLineup::WheelScale(Id);
    const double Rim=T.Flange(I)*.01*T.RimScale;
    const int Length=Duration[int(Trial)];
    double TimeLeft=0.,Path=0.,AtCircle=0.,AtRelease=0.,ReleaseSpeed=0.,Partial=0.,Held=0.;
    double Turns=0.,BeforeTurns=0.,RestPath=0.,MaxGap=0.,AtGrip=0.;
    int Tick=0,Circle=0,Release=0;
    for (int Frame=0; Frame<Length*Hz; ++Frame)
    {
        TimeLeft+=float(1./Hz);
        while (TimeLeft>=StepTime)
        {
            TimeLeft-=StepTime;
            PosadkaDrive::Controls Keys;
            if (Trial==Mode::Stock) Keys=R.Input(Tick,-Side);
            if (Manoeuvre && Tick>=60 && Tick<270) Keys.Steering=-Side;
            if (Manoeuvre && Tick>=72 && Tick<132) Keys.Throttle=-1.;
            if (Park && Tick>=Rate*6 && Tick<Rate*15)
            {
                Keys.Throttle=D.Forward()>.11 ? -1. : 0.;
                Keys.Handbrake=D.Forward()<1.;
            }
            else if (Tick>=270 && D.Forward()<15.) Keys.Throttle=1.;
            const double Previous=Belt.Wear;
            const double Spin=R.Spin[I];
            R.OnRoad(Keys,0.);
            ++Tick;
            const double Speed=std::hypot(D.Vx,D.Vy);
            const double Grip=T.Grip(I,D.Wetness);
            const double Radius=T.RollingRadius(I,D.Spec.WheelRadius);
            Path+=Speed*StepTime;
            Turns+=std::abs(std::remainder(R.Spin[I]-Spin,2.*std::numbers::pi))/(2.*std::numbers::pi);
            const Sample Current{{R.X,R.Y,R.Z,D.Vx,D.Vy,D.Yaw,D.YawRate,D.Steer,R.Slip,
                R.Load,T.Air[I],Cord.Tear,Bead.Shift,Bead.Angle,Bead.Arc,Belt.Wear,R.Spin[I],
                R.Travel[I],Radius,Grip,double(T.Bare(I)),R.Arch.Wheel[I].MetalSlip},Belt.Damage};
            for (double V:Current.State) Check(std::isfinite(V),"nonfinite state");
            if (Hz==Rate) Ref.at(Tick-1)=Current;
            else Check(Ref.at(Tick-1)==Current,"frame-dependent result");
            Check(!T.Overturned && T.Mask==(Hit==Impact::Stock ? 0u : 1u<<I),"unexpected tyre or overturn");
            Check(Belt.Wear>=Previous && Belt.Wear<=1. && T.Bare(I)==(Belt.Wear==1.),"nonmonotonic wear");
            for (int K=0; K<4; ++K) if (K!=I)
                Check(!T.Bare(K) && T.Belt[K].Wear==0.,"adjacent wheel affected");
            if (!Manoeuvre) Check(Belt.Wear==0.,"wear without combined damage");
            if (!Circle && Bead.Loss()>=1.) { Circle=Tick; AtCircle=Path; }
            if (Park && Tick==Rate*10) { Held=Belt.Wear; RestPath=Path; }
            if (Park && Tick>Rate*10 && Tick<=Rate*15)
                Check(Path-RestPath<1.e-6 && Belt.Wear==Held,"separation while parked");
            if (Tick==Rate*6)
            {
                Partial=Belt.Wear;
                if (Manoeuvre) Check(Circle && Partial>0. && Partial<1.,"expected partial belt damage");
            }
            if (T.Bare(I))
            {
                if (!Release)
                {
                    Release=Tick;
                    AtRelease=Path;
                    ReleaseSpeed=Speed;
                    BeforeTurns=Turns;
                    AtGrip=Grip;
                    Check(T.Air[I]==0. && Cord.Tear>0. && Bead.Loss()>.82,"release with intact tyre");
                    Check(std::abs(.01*PosadkaTyres::MetalHeight(T,Id,I,0.)-Rim)<1.e-9,"flange support");
                    Check(std::all_of(Belt.Damage.begin(),Belt.Damage.end(),[](float X){return X==1.f;}),
                          "local injury lost entire tread");
                }
                {
                    const double Vertical=std::cos(D.Pitch)*std::cos(D.Roll);
                    const double Z=R.Z+R.Offset(I).Z+R.H[I].Z+.01*R.Travel[I]*Vertical;
                    MaxGap=std::max(MaxGap,std::abs(Z-Rim));
                }
                Check(std::abs(Radius-Rim)<1.e-9 && Grip>0. && Grip<.11,"bare contact");
            }
        }
    }
    Check(Tick==Length*Rate && (Release!=0)==ExpectBare,"wrong final state");
    if (ExpectBare)
    {
        Check(AtRelease>AtCircle && Path-AtRelease>15. && Turns-BeforeTurns>5.,"no travel on bare rim");
        Check(MaxGap<1.e-5,"rim does not follow road");
    }
    if (Park) Check(Held>=Partial && Held<1.,"invalid stop wear");
    if (Trial==Mode::Resume) Check(Release>Rate*15,"no resumed wear");
    if (Trial==Mode::Spike) Check(T.Air[I]==0. && Cord.Tear==0.,"spike did not stay distinct");
    if (Trial==Mode::Straight) Check(Cord.Tear>0. && Bead.Loss()==0.,"straight tear dislodged bead");
    std::cout<<Id<<','<<D.Spec.Type<<','<<Cases[int(Trial)]<<','<<Side<<','<<Wet<<','<<Hz<<','<<Tick
        <<','<<T.Flange(I)<<','<<T.RimScale<<','<<Circle*StepTime<<','<<AtCircle<<','<<Partial<<','<<Held
        <<','<<Release<<','<<Release*StepTime<<','<<AtRelease<<','<<ReleaseSpeed*3.6<<','<<AtGrip
        <<','<<Belt.Wear<<','<<T.Bare(I)<<','<<Path<<','<<(Release ? Path-AtRelease : 0.)
        <<','<<(Release ? Turns-BeforeTurns : 0.)<<','<<MaxGap<<','<<std::hypot(D.Vx,D.Vy)*3.6<<'\n';

    T.Restore();
    Check(T.Flange(I)*.01*T.RimScale==Rim && !T.Damaged(),"repair changed wheel");
    for (int K=0; K<Rate; ++K)
    {
        R.OnRoad({},0.);
        for (int J=0; J<4; ++J)
            Check(!T.Bare(J) && T.Belt[J].Wear==0. && T.Air[J]==1. && !T.Carcass[J].Tear &&
                T.Bead[J].Loss()==0. && T.Grip(J,D.Wetness)==1.,"repair did not persist");
    }
    Check(std::all_of(Belt.Damage.begin(),Belt.Damage.end(),[](float X){return X==0.f;}),"remaining sector");
}

void Skidding()
{
    Rig R(3,1,0,Impact::Stock);
    auto& D=R.D;
    D.Tyres.Air[3]=0.;
    D.Tyres.Belt[3].Wear=1.;
    D.Tyres.Mask=8;
    D.Vx=12.;
    D.Vy=5.;
    PosadkaDrive::Contact P[4];
    bool Touch[4]={true,true,true,true};
    for (int I=0;I<4;++I) P[I]={R.H[I].X,R.H[I].Y,0.,true,0.};
    auto Step=[&](bool Brake)
    {
        R.Arch.Step(D,P,Touch,R.Travel,R.Spin,Brake);
        return R.Arch.Wheel[3].MetalSlip;
    };
    Check(std::abs(Step(true)-13.)<1.e-7,"locked rim");
    Check(std::abs(Step(false)-5.)<1.e-7,"lateral skid");
    D.Vy=0.;
    Check(Step(false)<1.e-7,"free rolling");
    Touch[3]=false;
    Check(Step(true)==0.,"airborne");
    Touch[3]=true;
    D.Tyres.Overturned=true;
    Check(Step(true)==0.,"inverted");
}

void Matrix()
{
    std::cout<<"variant,car,test,side,wet,hz,ticks,flange_cm,scale,circle_s,circle_m,wear_6s,parked_wear,"
        "release_tick,release_s,release_m,release_kmh,bare_grip,wear,bare,path_m,bare_m,bare_turns,max_gap_m,end_kmh\n";
    std::vector<Sample> Ref(Rate*std::ranges::max(Duration));
    for (int Id=0; Id<PosadkaLineup::Count; ++Id)
        for (Mode Trial:{Mode::Stock,Mode::Spike,Mode::Straight,Mode::Brief,Mode::Stop,Mode::Resume,Mode::Drive})
            for (int Wet:{0,1}) for (int Side:{-1,1}) for (int Hz:{120,60,30})
            {
                try { Drive(Id,Side,Wet,Trial,Hz,Ref); }
                catch (...)
                {
                    std::cerr<<Id<<','<<Cases[int(Trial)]<<','<<Side<<','<<Wet<<','<<Hz<<' ';
                    throw;
                }
            }
}
}

int main(int Argc,char** Argv)
try
{
    std::cout<<std::setprecision(14);
    if (Argc>=2 && std::string_view(Argv[1])=="--trace")
    {
        if (Argc>3 || (Argc==3 && std::string_view(Argv[2])!="--wet")) return 2;
        Trace(Argc==3);
    }
    else if (Argc==1) { Skidding(); Matrix(); }
    else return 2;
    return std::cout.flush() ? 0 : 2;
}
catch (const std::exception& Error)
{
    std::cerr<<Error.what()<<'\n';
    return 1;
}
