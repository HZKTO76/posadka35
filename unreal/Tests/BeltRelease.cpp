// c++ -std=c++20 -O3 -Wall -Wextra -Wshadow -Werror -pedantic -ITests Tests/BeltRelease.cpp -o Saved/BeltRelease
// Saved/BeltRelease [--report] [--trace] > Saved/BeltRelease.csv
// Как в BareDrive, скорости и нагрузки по шагам 120 Гц. --report допускает
// прежнюю ступень сил для сравнения, остальные проверки активны в обоих режимах.
#include "BeadRig.h"
#include "../Source/Posadka35/PosadkaTyreSeat.h"
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <string_view>

namespace
{
using namespace BeadTest;
using Tyre=PosadkaTyres::Damage;
struct Contact
{
    double Drag,Grip,Radius,Drop;
    bool operator==(const Contact&) const=default;
};

// Сравниваем на одной скорости и при одинаковой нормированной опоре.
// Loss возвращает ускорение, а не силу в ньютонах.
Contact Eval(const Rig& R,const Tyre& T,double U)
{
    const int K=R.I;
    const auto& D=R.D;
    std::array<double,4> Loads{};
    Loads[K]=1.;
    const auto A=T.Loss(U,D.HalfTrack,D.RearArm(),Loads);
    const auto B=T.Loss(-U,D.HalfTrack,D.RearArm(),Loads);
    const auto Off=T.Loss(U,D.HalfTrack,D.RearArm(),std::array<double,4>{});
    const auto Stop=T.Loss(0.,D.HalfTrack,D.RearArm(),Loads);
    Check(A.Drag*U>=0. && A.Drag==-B.Drag && A.Torque==-B.Torque,"resistance direction");
    Check(Off.Drag==0. && Off.Torque==0. && Stop.Drag==0. && Stop.Torque==0.,"unsupported or stationary drag");
    Check(std::abs(A.Torque-(K ? 1. : -1.)*A.Drag*D.HalfTrack)<1.e-10,"resistance arm");
    const double Grip=T.Grip(K,D.Wetness),Radius=T.RollingRadius(K,D.Spec.WheelRadius);
    Check(Grip>0. && Grip<=1. && Radius>=.01*T.Flange(K)*T.RimScale-1.e-8,"invalid contact");
    return {A.Drag,Grip,1000.*Radius,10.*T.RimScale*PosadkaTyres::MaterialDrop(T,K)};
}

struct Result
{
    int Tick=0;
    double Speed=0.,Load=0.,Wear=0.,Tilt=0.,AfterTilt=0.,Z0=0.,Z1=0.,Margin0=0.,Margin1=0.;
    double Phase0=0.,Phase1=0.,Spin0=0.,Spin1=0.,Tear=0.,TearAngle=0.,Slip=0.,BeadAngle=0.,Arc=0.,Dent=0.;
    Contact Start{},Late{},Before{},After{};
    double DragStep=0.,GripStep=0.,RadiusStep=0.;
    bool operator==(const Result&) const=default;
};

// Плоская дорога. В отличие от осевой оценки высоты в BeadRig, высота
// самой ступицы зависит от наклона кузова вместе с её локальным Z.
// Оценка до огибающей без замятий, развала установки и крена опрокидывания.
void Support(const Rig& R,int Id,double& Z,double& Tilt,double& Gap,double& Phase)
{
    const auto& D=R.D;
    const int I=R.I;
    const double Up=std::cos(D.Pitch)*std::cos(D.Roll);
    Z=1000.*(R.Z+R.Offset(I).Z+(R.H[I].Z+.01*R.Travel[I])*Up);
    const double Steer=D.WheelAngle(R.H[I].Y);
    Tilt=std::asin(std::clamp(-std::sin(Steer)*std::sin(D.Pitch)-
        std::cos(Steer)*std::cos(D.Pitch)*std::sin(D.Roll),-1.,1.));
    const double U=std::cos(Steer)*std::sin(D.Pitch)-std::sin(Steer)*std::cos(D.Pitch)*std::sin(D.Roll);
    Phase=R.Spin[I]-std::atan2(U,Up);
    Gap=Z-10.*PosadkaTyres::MetalHeight(D.Tyres,Id,I,Tilt);
}

Result Run(int Id,int Side,int Wet,int Rate,bool Report,bool Trace)
{
    Rig R(Id,Side,Wet,Impact::Sidewall);
    auto& D=R.D;
    const int I=R.I;
    auto& T=D.Tyres;
    D.Vx=65./3.6;
    T.RimScale=PosadkaLineup::WheelScale(Id);
    Result Out;
    for (int Frame=0;Frame<45*Rate;++Frame)
    for (int Step=0;Step<120/Rate;++Step)
    {
        const int Tick=Frame*(120/Rate)+Step;
        PosadkaDrive::Controls Input;
        if (Tick>=60 && Tick<270) Input.Steering=-Side;
        if (Tick>=72 && Tick<132) Input.Throttle=-1.;
        if (Tick>=270 && D.Forward()<15.) Input.Throttle=1.;
        const Tyre Previous=T;
        const double U=D.Forward();
        Support(R,Id,Out.Z0,Out.Tilt,Out.Margin0,Out.Phase0);
        Out.Spin0=R.Spin[I];
        R.OnRoad(Input,0.);
        Check(T.Belt[I].Wear>=Previous.Belt[I].Wear && T.Belt[I].Wear<=1.,"wear decreased");
        if (T.Belt[I].Wear>.80)
        {
            // Сравнение на каждом шаге с контрольной скоростью 54 км/ч.
            // Рост скорости автомобиля от газа здесь не смешивается с
            // переходом механических характеристик самого колеса.
            const auto A=Eval(R,Previous,15.),B=Eval(R,T,15.);
            Out.DragStep=std::max(Out.DragStep,std::abs(B.Drag-A.Drag));
            Out.GripStep=std::max(Out.GripStep,std::abs(B.Grip-A.Grip));
            Out.RadiusStep=std::max(Out.RadiusStep,std::abs(B.Radius-A.Radius));
            Check(B.Drag<=A.Drag+1.e-10 && B.Grip<=A.Grip+1.e-10 && B.Radius<=A.Radius+1.e-10,"oscillation");
            if (Trace)
                std::cout<<Wet<<','<<Tick+1<<','<<T.Belt[I].Wear<<','<<D.Forward()<<','<<R.Load
                    <<','<<B.Drag<<','<<B.Grip<<','<<B.Radius<<','<<B.Drop<<','<<int(T.Bare(I))<<'\n';
        }
        if (!T.Bare(I)) continue;
        Check(R.Supported && !T.Overturned && T.Air[I]==0. && Previous.Belt[I].Wear<1.,"invalid separation");
        Out.Tick=Tick+1; Out.Wear=Previous.Belt[I].Wear; Out.Load=R.Load; Out.Speed=U;
        Support(R,Id,Out.Z1,Out.AfterTilt,Out.Margin1,Out.Phase1);
        Out.Spin1=R.Spin[I];
        Out.Tear=Previous.Carcass[I].Tear;
        Out.TearAngle=Previous.Carcass[I].Angle;
        Out.Slip=Previous.Bead[I].Shift;
        Out.BeadAngle=Previous.Bead[I].Angle;
        Out.Arc=Previous.Bead[I].Arc;
        Out.Dent=Previous.DentCM(I);
        Out.Before=Eval(R,Previous,U);
        Out.After=Eval(R,T,U);
        // Выделяем влияние износа из состояния того же колеса. Участок
        // после пробоя до начала истирания должен сохранять прежние силы.
        auto Probe=Previous;
        Probe.Belt[I]={};
        Out.Start=Eval(R,Probe,U);
        Probe.Belt[I].Damage.fill(.95f);Probe.Belt[I].Wear=.95f;
        Out.Late=Eval(R,Probe,U);
        const double Sag=1.+1.15*Previous.Bead[I].Loss();
        Check(std::abs(Out.Start.Drag-std::clamp(U,-1.,1.)*(.24+.012*std::abs(U))*Sag)<1.e-8,"early drag changed");
        Check(std::abs(Out.Start.Grip-.21*(1.-.45*Previous.Bead[I].Loss()))<1.e-8,"early grip changed");
        Check(std::abs(Out.After.Grip-(.095-.034*Wet))<1.e-8,"bare grip changed");
        Check(std::abs(Out.After.Drag-std::clamp(U,-1.,1.)*(.21+.004*std::abs(U)))<1.e-8,"bare drag changed");
        Check(std::abs(Out.After.Radius-10.*T.Flange(I)*T.RimScale)<1.e-8,"wrong bare radius");
        if (!Report)
        {
            // Ограничение проверяет всю последнюю пятую часть износа.
            Check(Out.DragStep<.02 && Out.GripStep<.002 && Out.RadiusStep<.2,"abrupt load transfer");
            Check(Out.Start.Drag>Out.Late.Drag && Out.Late.Drag>Out.Before.Drag &&
                  Out.Start.Grip>Out.Late.Grip && Out.Late.Grip>Out.Before.Grip &&
                  Out.Start.Radius>Out.Late.Radius && Out.Late.Radius>Out.Before.Radius,"no intermediate state");
            Check(Out.Start.Drop==Out.Late.Drop && Out.Late.Drop==Out.Before.Drop,"premature belt removal");
            const auto Smaller=[](double A,double B,double C){return std::abs(B-C)<std::abs(A-C);};
            Check(Smaller(Out.Start.Radius,Out.Before.Radius,Out.After.Radius),"no radius transition");
            Check(Smaller(Out.Start.Drag,Out.Before.Drag,Out.After.Drag),"no drag transition");
            Check(Smaller(Out.Start.Grip,Out.Before.Grip,Out.After.Grip),"no grip transition");
        }
        for (int J=0;J<120;++J)
        {
            R.OnRoad({},0.);
            Check(T.Bare(I) && Eval(R,T,U)==Out.After,"bare contact changed");
        }
        T.Restore();
        const auto Fixed=Eval(R,T,U);
        Check(!T.Bare(I) && Fixed.Grip==1. && Fixed.Drag==0. && Fixed.Drop==0.,"repair");
        return Out;
    }
    Check(false,"no separation");return Out;
}
}
int main(int Count,char** Args)
try
{
    bool Trace=false,Report=false;
    for (int K=1;K<Count;++K)
    {
        if (std::string_view(Args[K])=="--trace") Trace=true;
        else if (std::string_view(Args[K])=="--report") Report=true;
        else return 2;
    }
    if (Trace)
    {
        std::cout<<std::setprecision(12)<<"wet,tick,wear,mps,load_n,drag_at15_mps2,grip,radius_mm,drop_mm,bare\n";
        for (int Wet:{0,1}) Run(PosadkaLineup::Torp,1,Wet,120,Report,true);
        return !std::cout;
    }
    std::cout<<std::setprecision(12)<<"id,side,wet,hz,tick,u_mps,load_n,wear_before,drag0_mps2,drag95_mps2,"
        "drag_before_mps2,drag_after_mps2,step_drag_mps2,grip0,grip95,grip_before,grip_after,step_grip,"
        "radius0_mm,radius95_mm,radius_before_mm,radius_after_mm,step_radius_mm,"
        "drop_before_mm,drop_after_mm,hub_before_mm,hub_after_mm,step_hub_mm,tilt_before_rad,tilt_after_rad,"
        "metal_before_mm,metal_after_mm,down_phase_before_rad,down_phase_after_rad,spin_before,spin_after,"
        "tear,tear_angle,bead_shift,bead_angle,bead_arc,dent_cm,max_drag_step,max_grip_step,max_radius_step_mm\n";
    for (int Id=0;Id<PosadkaLineup::Count;++Id)
    for (int Side:{-1,1})
    for (int Wet:{0,1})
    {
        Result Ref;
        for (int Hz:{120,60,30})
        {
            const auto A=Run(Id,Side,Wet,Hz,Report,false);
            if (Hz==120) Ref=A;
            else Check(Ref==A,"different frame grouping");
            const auto& B=A.Before;
            const auto& C=A.After;
            std::cout<<Id<<','<<Side<<','<<Wet<<','<<Hz<<','<<A.Tick<<','<<A.Speed<<','<<A.Load<<','<<A.Wear
                <<','<<A.Start.Drag<<','<<A.Late.Drag<<','<<B.Drag<<','<<C.Drag<<','<<C.Drag-B.Drag
                <<','<<A.Start.Grip<<','<<A.Late.Grip<<','<<B.Grip<<','<<C.Grip<<','<<C.Grip-B.Grip
                <<','<<A.Start.Radius<<','<<A.Late.Radius<<','<<B.Radius<<','<<C.Radius<<','<<C.Radius-B.Radius
                <<','<<B.Drop<<','<<C.Drop<<','<<A.Z0<<','<<A.Z1<<','<<A.Z1-A.Z0<<','<<A.Tilt<<','<<A.AfterTilt
                <<','<<A.Margin0<<','<<A.Margin1<<','<<A.Phase0<<','<<A.Phase1<<','<<A.Spin0<<','<<A.Spin1
                <<','<<A.Tear<<','<<A.TearAngle<<','<<A.Slip<<','<<A.BeadAngle<<','<<A.Arc<<','<<A.Dent<<','<<A.DragStep<<','<<A.GripStep<<','<<A.RadiusStep<<'\n';
        }
    }
    return 0;
}
catch(const std::exception& Err)
{
    std::cerr<<Err.what()<<'\n';return 1;
}
