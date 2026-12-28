// Из unreal: g++ -std=c++20 -O2 Tests/TyreFailure.cpp -o Saved/TyreFailure
// Saved/TyreFailure > Saved/tyres.csv
#include "../Source/Posadka35/PosadkaWheelhouse.h"
#include "../Source/Posadka35/PosadkaTyreSeat.h"
#include <cstdio>
#include <stdexcept>

namespace
{
using namespace PosadkaDrive;
using namespace PosadkaDamage;
using PosadkaTyres::Failure;

void Check(bool Valid,const char* Reason)
{
    if (!Valid) throw std::runtime_error(Reason);
}

struct Rig
{
    State D;
    Wheelhouse Arch;
    Contact Hub[4]{};
    bool Ground[4]={true,true,true,true};
    double Stroke[4]{},Spin[4]{};
    explicit Rig(int Id=3,bool Wet=false)
    {
        D.Spec=PosadkaLineup::Cars[Id].Spec;
        D.AllWheelDrive=PosadkaLineup::Offroad(Id);
        D.MassHeight=D.AllWheelDrive ? .72 : Id==19 ? .47 : .53;
        D.SetRoadWetness(Wet ? 1. : 0.,true);
        for (int I=0;I<4;++I)
        {
            const auto P=StockHub(Id,I)*.01;
            Hub[I].X=P.X; Hub[I].Y=P.Y; Hub[I].Hit=true;
            Arch.Wheel[I].Side=P.Y;
            Arch.Wheel[I].Width=Id ? 8.925*PosadkaLineup::WheelWidthScale(Id) : 10.2;
            D.Tyres.SetRim(I/2,PosadkaLineup::SplitRims(Id) || PosadkaLineup::Cars[Id].Source==1 ? 2 : 0);
        }
        if (PosadkaLineup::Rim14(Id)) D.Tyres.StockFlange.fill(20.37);
        D.HalfTrack=Hub[1].Y; D.RearHalfTrack=Hub[3].Y;
    }
    void Tick(bool Brake=false)
    {
        Arch.Step(D,Hub,Ground,Stroke,Spin,Brake);
        for (int I=0;I<4;++I)
            if (!Brake || I<2)
                Spin[I]+=D.HubSpeed(Hub[I],Hub[I].Y,0.)*Arch.Wheel[I].Roll*StepTime/(1.-D.Tyres.Collapse(I));
    }
    double Energy() const { return .5*D.Spec.Kg*(D.Vx*D.Vx+D.Vy*D.Vy+1.35*D.YawRate*D.YawRate); }
};
void Trace(const char* Trial,int Tick,const Rig& R)
{
    const auto& T=R.D.Tyres;
    const auto& C=T.Carcass[1];
    std::printf("%s,%d,%.9f,%u,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f\n",
        Trial,Tick,Tick*StepTime,T.Mask,T.Air[1],T.Grip(1),PosadkaTyres::MaterialDrop(T,1),
        C.Fatigue,C.Tear,C.Angle,R.D.Forward(),R.D.YawRate,R.Arch.Wheel[1].Roll,R.Arch.Wheel[1].Force);
}

bool SideHit(Rig& R,double Speed,int I=1)
{
    const double Y=I%2 ? 1. : -1.;
    const auto H=StockHub(3,I)*.01;
    const Point P=H+Point{.24*std::cos(.7),.0825*Y,.24*std::sin(.7)};
    bool Hit=false;
    for (int K=0;K<4;++K)
        Hit|=Wheelhouse::StrikeAt(R.D,K,StockHub(3,K)*.01,P,{0.,-Y,0.},.0825,Speed,.10,R.Spin[K],0.);
    return Hit;
}

void Direct()
{
    for (int I=0;I<4;++I)
    {
        Rig R;
        R.Spin[I]=.35;
        Check(SideHit(R,10.,I) && R.D.Tyres.Mask==(1u<<I),"wrong corner");
        const auto& C=R.D.Tyres.Carcass[I];
        Check(C.Tear>0. && std::abs(C.Angle-1.05)<1.e-6 && !SideHit(R,15.,I),"unstable local angle");
    }
    Rig Light,Low,Past,Partial,Soft;
    for (int I=0;I<500;++I) SideHit(Light,2.5);
    Check(!Light.D.Tyres.Damaged(),"parking tap");
    const Point H=StockHub(3,1)*.01;
    for (Point V: {Point{0.,.08,.45},Point{.79,.08,0.},Point{0.,.32,.03},Point{.21,-.08,0.}})
        Wheelhouse::StrikeAt(Past.D,1,H,H+V,{0.,-1.,0.},.0825,24.,.15,0.,0.);
    Wheelhouse::StrikeAt(Past.D,1,H,H+Point{.1,.08,.10},{-.995,-.10,0.},.0825,28.,.15,0.,0.);
    Check(!Past.D.Tyres.Damaged(),"glancing or distant hit");
    Low.D.Tyres.SetRim(0,1);
    Check(SideHit(Low,4.55) && !SideHit(Soft,4.55),"rim size has no effect");
    Check(Soft.D.Tyres.Carcass[1].Fatigue>0. && SideHit(Soft,5.),"repeated damage not accumulated");
    Partial.D.Tyres.Pierce(1);
    Partial.D.Tyres.Air[1]=.25;
    Check(SideHit(Partial,4.65),"puncture cannot progress to rupture");

    Rig A,B;
    auto& T=A.D.Tyres;
    Trace("side",-1,A);
    Check(SideHit(A,10.) && T.Carcass[1].Tear==1. && T.Carcass[1].Cause==Failure::Sidewall,"lateral rupture");
    B.D.Tyres.Pierce(1);
    int Flat=0,Spike=0;
    for (int J=0;J<=500;++J)
    {
        if (J)
        {
            T.Leak(StepTime,0.);
            B.D.Tyres.Leak(StepTime,0.);
        }
        if (J<=20 || J%20==0) { Trace("side",J,A); Trace("spike",J,B); }
        if (!Flat && T.Air[1]==0.) Flat=J;
        if (!Spike && B.D.Tyres.Air[1]==0.) Spike=J;
    }
    Check(!T.Leaking() && !B.D.Tyres.Leaking(),"stale leak");
    Check(Flat>0 && Flat<20 && Spike>300 && std::abs(PosadkaTyres::MaterialDrop(T,1)-8.63)<1.e-5,"pressure history");
    Check(T.Grip(1)<.22 && T.Grip(0)==1. && T.Angle==0. && !T.Overturned,"stationary trip");
    std::fprintf(stderr,"2114 stationary, FR rupture %d ticks, spike %d ticks, %.3f cm\n",
                 Flat,Spike,PosadkaTyres::MaterialDrop(T,1));
    for (int Size=0;Size<4;++Size)
    {
        T.SetRim(0,Size);
        Check(28.08*(1.-T.Collapse(1))>=T.Flange(1)+.34999,"on the rim");
    }
    T={};
    Check(!T.Damaged() && T.Air[1]==1. && T.Collapse(1)==0. && T.Grip(1)==1.,"repair");
}

void RoadEdges()
{
    for (int Id=0;Id<PosadkaLineup::Count;++Id)
    for (int I=0;I<4;++I)
    for (double Sign:{1.,-1.})
    {
        Rig R(Id),Landing(Id);
        R.D.Vx=Sign*30./3.6;
        R.Arch.RoadHit(R.D,I,8.,true,0.);
        R.Arch.RoadHit(R.D,I,8.05,true,0.);
        Check(!R.D.Tyres.Damaged(),"slow kerb");
        R.D.Vx=Sign*25.;
        R.Arch.RoadHit(R.D,I,8.06,true,0.);
        Check(!R.D.Tyres.Damaged(),"road joint");
        R.Arch.RoadHit(R.D,I,8.16,true,0.);
        Check(R.D.Tyres.Mask==(1u<<I) && R.D.Tyres.Carcass[I].Cause==Failure::BottomOut,"sharp kerb");
        Landing.D.Vz=-2.;
        Landing.Arch.RoadHit(Landing.D,I,0.,true,0.);
        Check(!Landing.D.Tyres.Damaged(),"short jump");
        Landing.Arch.RoadHit(Landing.D,I,.5,false,0.);
        Landing.D.Vz=-12.;
        Landing.Arch.RoadHit(Landing.D,I,0.,true,0.);
        Check(Landing.D.Tyres.Mask==(1u<<I),"hard landing");
    }
}

int LoadTest(double Ratio,double Pressure,double Speed,int Hz,bool Log=false)
{
    Rig R;
    R.D.Tyres.Air[1]=Pressure;
    R.D.Vx=Speed;
    for (int Frame=0;Frame<180*Hz;++Frame)
    for (int Sub=0;Sub<120/Hz;++Sub)
    {
        const int J=Frame*(120/Hz)+Sub+1;
        const double Turns=std::abs(Speed)*StepTime/(2.*std::numbers::pi*R.D.Spec.WheelRadius);
        const double Arc=std::copysign(Turns*2.*std::numbers::pi,Speed);
        R.D.Tyres.Work(1,Turns,Ratio,0.,R.Spin[1]+Wheelhouse::Down,Arc,0.);
        R.Spin[1]+=Arc;
        if (Log && (J==1 || J%120==0 || R.D.Tyres.Mask)) Trace("overload",J,R);
        if (R.D.Tyres.Mask)
        {
            Check(R.D.Tyres.Mask==2 && R.D.Tyres.Carcass[1].Cause==Failure::Overload,"overload cause");
            return J;
        }
    }
    return 0;
}

void Work()
{
    const int T=LoadTest(2.,1.,20.,120,true);
    const int Soft=LoadTest(2.,.7,20.,120);
    Check(T>0 && Soft>0 && Soft<T && LoadTest(2.,1.,20.,30)==T && LoadTest(2.,1.,20.,60)==T,"frame rate");
    Check(std::abs(LoadTest(2.,1.,10.,60)-2*T)<=1 && !LoadTest(1.,1.,20.,60) &&
          !LoadTest(3.,1.,0.,60),"not based on rolling distance");
    std::fprintf(stderr,"double rating, 20 m/s, 100%% %d ticks, 70%% %d ticks\n",T,Soft);
    Rig Jam,Off,Hold,Free;
    for (auto* P:{&Jam,&Off,&Hold,&Free}) P->D.Vx=25.;
    Jam.Arch.Wheel[1].Gap.Nose=15.;
    Off.Arch.Wheel[1].Gap.Nose=15.;
    Off.Ground[1]=false;
    Hold.Arch.Wheel[3].Gap.Tail=8.;
    Jam.Tick(); Off.Tick(); Hold.Tick(true); Free.Tick();
    Check(Jam.D.Tyres.Mask==2 && Jam.D.Tyres.Carcass[1].Cause==Failure::Pinch,"crushed arch");
    Check(Off.Arch.Wheel[1].Force==0. && Off.D.Vx==25. && Hold.D.Vx==25. && !Hold.D.Tyres.Damaged(),"unsupported drag");
    Check(Jam.D.Vx<Free.D.Vx && Jam.Arch.Wheel[1].Roll<1.,"jammed wheel rolls freely");
    for (int J=0;J<50;++J)
    {
        Jam.D.AxleAcceleration=0.;
        Jam.Tick();
        if (J>=30) Check(Jam.Arch.Wheel[1].Roll<1.e-8,"locked wheel starts spinning");
    }
    Rig Parked;
    auto& Bent=Parked.Arch.Wheel[1];
    Bent.Gap.Nose=20.;
    double At=0.;
    Bent.LastPinch=Bent.Gap.Pinch(Parked.D.Spec.WheelRadius*100.,Bent.Width,0.,0.,At);
    for (int J=0;J<600;++J) Parked.Tick();
    Check(!Parked.D.Tyres.Damaged(),"old dent causes another impact");
    Rig Slow;
    for (int J=0;J<=180;++J)
    {
        Slow.Arch.Wheel[1].Gap.Nose=.1*J;
        Slow.Tick();
    }
    Check(Slow.D.Tyres.Mask==2 && Slow.D.Tyres.Carcass[1].Cause==Failure::Pinch,"quasistatic crush");
    Rig Rub;
    Rub.D.Vx=25.;
    Rub.Arch.Wheel[1].Gap.Tail=7.;
    for (int J=0;J<360 && !Rub.D.Tyres.Mask;++J)
    {
        const double E=Rub.Energy();
        Rub.D.AxleAcceleration=0.; // На стенде нет тяги и основного шага Advance.
        Rub.Tick();
        Check(Rub.Energy()<=E+1.e-6,"rubbing adds energy");
        if (J%10==0 || Rub.D.Tyres.Mask) Trace("rub",J+1,Rub);
    }
    Check(Rub.D.Tyres.Mask==2 && Rub.D.Tyres.Carcass[1].Cause==Failure::Pinch,"arch abrasion");
}
// Нагрузка от массы идёт через ту же точку входа, что и в APosadkaCar.
// Стенд держит скорость и удвоенную расчётную нагрузку на передней оси.
void AxleLoad()
{
    Rig R;
    const double Radius=R.D.Spec.WheelRadius;
    const double Rating=4600.*std::pow(Radius/.285,2.)*(R.Arch.Wheel[1].Width/8.9);
    R.D.Spec.Kg=4.*Rating/(Gravity*R.D.StaticBias());
    for (int I=0;I<600;++I) R.Tick();
    Check(!R.D.Tyres.Damaged(),"payload while parked");
    R.D.Vx=20.;
    int Tick=0;
    while (!R.D.Tyres.Mask && Tick<6000)
    {
        R.Tick();
        ++Tick;
    }
    Check(R.D.Tyres.Mask==3 && R.D.Tyres.Carcass[1].Cause==Failure::Overload &&
          std::abs(Tick-LoadTest(2.,1.,20.,60))<=1,"load not transferred from axle");
    std::fprintf(stderr,"rolling axle overload from supported mass %d ticks, mask %u\n",Tick,R.D.Tyres.Mask);
}

void Normal()
{
    for (int Id=0;Id<PosadkaLineup::Count;++Id)
    for (bool Wet:{true,false})
    {
        Rig A(Id,Wet);
        A.D.Vx=24.;
        Road R(A.Hub,0.,0.);
        double Z=0.;
        for (int J=0;J<1200;++J)
        {
            A.D.Advance({J<180 ? .45 : -1.,std::sin(.023*J),false},R,Z);
            A.Tick();
            Check(!A.D.Tyres.Mask && std::isfinite(A.Energy()),"ordinary handling");
        }
    }
}
}
int main()
{
    std::puts("scenario,tick,time_s,mask,pressure_fr,grip_fr,drop_cm,fatigue,tear,local_angle_rad,forward_mps,yaw_rate,roll_fraction,drag_N");
    Direct(); RoadEdges(); Work(); AxleLoad(); Normal();
    std::fprintf(stderr,"TyreFailure OK, 24 cars, all corners, forward and reverse, dry and wet\n");
}
