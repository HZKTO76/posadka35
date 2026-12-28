// Автономные проверки импульса острой кромки, локального замина и ремонта.
// Вывод — снимки всех колёс при разных углах, скоростях и остаточном давлении.
#include "BeadRig.h"
#include <cstdio>

namespace
{
using namespace BeadTest;
using PosadkaTyres::RimDamage;
constexpr double Pi=std::numbers::pi;
double Energy(const PosadkaDrive::State& D)
{
    return .5*D.Spec.Kg*(D.Vx*D.Vx+D.Vy*D.Vy+1.35*D.YawRate*D.YawRate);
}

void Hit(int Wheel,int Speed,int Sense,double Air,double Height,bool Exposed)
{
    Rig R(3,Wheel%2 ? 1 : -1,0,Impact::Stock);
    auto& D=R.D;
    auto& T=D.Tyres;
    auto& W=R.Arch.Wheel[Wheel];
    D.Yaw=2.18;
    D.Vx=Speed/3.6*std::cos(D.Yaw);
    D.Vy=Speed/3.6*std::sin(D.Yaw);
    D.YawRate=Sense*.34;
    D.Steer=Sense*.21;
    const double Side=Wheel%2 ? 1. : -1.;
    T.Pierce(Wheel);
    T.Air[Wheel]=Air;
    T.Carcass[Wheel].Tear=1.;
    T.RimDesign[Wheel/2]=11;
    auto& B=T.Bead[Wheel];
    if (Exposed)
    {
        B.Shift=Side;
        B.Arc=Pi;
    }
    auto& F=T.Rims[Wheel];
    R.Spin[Wheel]=Speed>0. ? -2.87 : -.92;
    bool Touch[4]{};
    Touch[Wheel]=true;
    PosadkaDrive::Contact Hub[4]{};
    for (int I=0;I<4;++I)
        Hub[I]={R.H[I].X,R.H[I].Y,0.,Touch[I],0.};
    const auto Step=[&](){R.Arch.Step(D,Hub,Touch,R.Travel,R.Spin,false);};
    const double A=Wheel<2 ? D.WheelAngle(W.Side) : 0.;
    const double Arm=Hub[Wheel].X*std::sin(A)-Hub[Wheel].Y*std::cos(A);
    const double U=D.Forward()*std::cos(A)+D.Right()*std::sin(A)+D.YawRate*Arm;
    const double Effective=D.Spec.Kg/(1.+Arm*Arm/1.35);
    const double Before=Energy(D),Yaw=D.YawRate;
    R.Arch.RoadHit(D,Wheel,Height,true,R.Spin[Wheel],0.);
    Step();
    const double Lost=Before-Energy(D);
    const double J=W.RimImpulse;
    Check(Lost>=-1.e-8 && W.RimWork<=Lost+1.e-8,"energy gain or excess plastic work");
    Check(std::abs(Lost-J*(std::abs(U)-.5*J/Effective))<1.e-7,"inconsistent linear and yaw energy");
    Check(std::abs(D.YawRate-Yaw+std::copysign(J,U)*Arm/(1.35*D.Spec.Kg))<1.e-10,"wrong axle torque");
    if (Air>=.40 || Height<.018) Check(!J && !F.Depth,"false rim impact");
    if (J && F.Depth)
    {
        Check(F.Depth<=.018*T.RimScale && F.At(F.Angle)==F.Depth,"dent out of range");
        Check(F.At(F.Angle+Pi)==0. && std::abs(F.At(F.Angle-2.*Pi)-F.Depth)<1.e-10,"dent not periodic");
        Check(std::abs(F.Angle-W.RimAngle)<1.e-10,"contact not fixed to rim");
        const double Radius=T.Flange(Wheel)*.01*T.RimScale;
        const double HeightAtHit=D.Spec.WheelRadius*(1.-T.Collapse(Wheel))-Height;
        const double Theta=std::acos(HeightAtHit/Radius);
        Check(RimDamage::Distance(F.Angle,R.Spin[Wheel]+Wheelhouse::Down+std::copysign(Theta,U))<1.e-9,
              "wrong quadrant on reverse");
    }
    for (int I=0;I<4;++I) if (I!=Wheel) Check(T.DentCM(I)==0.,"changed neighbouring rim");
    std::printf("%d,%d,%d,%.2f,%.0f,%d,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f\n",Wheel,Speed,Sense,Air,Height*1000.,
                Exposed,J,Lost,W.RimWork,F.Depth*1000.,F.Angle,D.YawRate-Yaw);
    Step();
    Check(!W.RimImpulse && !W.RimWork,"double count");
    if (F.Depth)
    {
        const auto Saved=F;
        const auto Seat=T.Flange(Wheel);
        T.RimDesign[Wheel/2]=12;
        Check(!T.DentCM(Wheel),"dent on a different design");
        T.RimDesign[Wheel/2]=11;
        Check(T.DentCM(Wheel)>0. && !F.Matches(Seat+1.,11),"lost or transferred rim");
        Check(F.Fold(300.,F.Angle+Pi,Seat,11,1.)>0. && F.Count()==2 && F.Angle==Saved.Angle &&
              F.Depth==Saved.Depth && F.At(F.Angle+Pi)>0.,"dent jumped to opposite sector");
        F.Fold(50.,F.Angle,Seat,11,1.);
        Check(F.Angle==Saved.Angle && F.Depth>=Saved.Depth,"repeat hit relaxed dent");
        T.Restore();
        Check(!T.Mask && !T.DentCM(Wheel) && !F.Depth && !B.Shift && T.Air[Wheel]==1. &&
              T.Flange(Wheel)==Seat && T.RimDesign[Wheel/2]==11,"repair changed fit");
    }
}

void Simultaneous()
{
    for (int Id=0;Id<PosadkaLineup::Count;++Id)
    for (int Axle:{0,1,2}) // 2 — обе оси
    for (int Speed:{-75,75,150})
    for (double Height:{.08,.14})
    {
        Rig R(Id,1,0,Impact::Stock);
        auto& D=R.D;
        D.Tyres.RimScale=PosadkaLineup::WheelScale(Id);
        D.Vx=Speed/3.6;
        const double Before=Energy(D);
        PosadkaDrive::Contact P[4]{};
        const bool Down[4]={true,true,true,true};
        for (int I=0;I<4;++I)
        {
            P[I]={R.H[I].X,R.H[I].Y,0.,true};
            if (Axle!=2 && Axle!=I/2) continue;
            D.Tyres.Pierce(I);
            D.Tyres.Air[I]=0.;
            R.Arch.RoadHit(D,I,Height,true,0.,0.);
        }
        R.Arch.Step(D,P,Down,R.Travel,R.Spin,false);
        double Work=0.;
        for (int I:{0,2})
        {
            if (Axle!=2 && Axle!=I/2) continue;
            const auto& L=R.Arch.Wheel[I];
            const auto& Right=R.Arch.Wheel[I+1];
            Check(L.RimImpulse>0. && L.RimImpulse==Right.RimImpulse && L.RimWork==Right.RimWork &&
                  D.Tyres.DentCM(I)==D.Tyres.DentCM(I+1),"asymmetric impulse on straight axle");
            Work+=L.RimWork+Right.RimWork;
        }
        Check(D.YawRate==0. && D.Vy==0. && D.Vx*Speed>0.,"spurious rotation from paired impacts");
        Check(Before-Energy(D)>=Work,"unfunded deformation on full width kerb");
    }
}

void Grade()
{
    // Ступица на плоскости с продольным и поперечным уклоном, затем перегиб.
    constexpr double H=PosadkaDrive::StepTime;
    for (double Speed:{-25.,25.})
    for (double Slope:{-.3,.3})
    {
        Rig R(3,1,0,Impact::Stock);
        auto& D=R.D;
        auto& W=R.Arch.Wheel[1];
        D.Tyres.Pierce(1);
        D.Tyres.Air[1]=0.;
        D.Vx=Speed;
        D.Vy=3.;
        D.YawRate=.9;
        const double Rate=RimDamage::SurfaceRate(-Slope,.12,1.,D.Vx,D.Vy,D.YawRate,R.H[1].X,R.H[1].Y);
        const double Expected=(Speed-D.YawRate*R.H[1].Y)*Slope-(D.Vy+D.YawRate*R.H[1].X)*.12;
        Check(std::abs(Rate-Expected)<1.e-10,"bad slope rate");
        R.Arch.RoadHit(D,1,0.,true,0.,Rate);
        R.Arch.RoadHit(D,1,H*Rate,true,0.,Rate);
        Check(!W.EdgeRise,"grade mistaken for a step");
        R.Arch.RoadHit(D,1,1.8*H*Rate,true,0.,0.);
        Check(!W.EdgeRise,"crest mistaken for a step");
        R.Arch.RoadHit(D,1,1.8*H*Rate+.05,true,0.,0.);
        Check(std::abs(W.EdgeRise-.05)<1.e-8,"real step suppressed");
        R.Arch.RoadHit(D,1,0.,false,0.,0.);
        R.Arch.RoadHit(D,1,.08,true,0.,0.);
        Check(!W.EdgeRise,"landing replayed last edge");
    }
}
}

int main()
{
    Grade();
    Simultaneous();
    std::puts("corner,kmh,yaw_sign,pressure,rise_mm,exposed,impulse_ns,removed_j,plastic_j,depth_mm,angle_rad,yaw_delta_rads");
    for (int I=0;I<4;++I)
    for (int Speed:{-80,-45,-10,10,45,80})
    for (int Sign:{-1,0,1})
    for (double Air:{0.,.15,.35,.4,.5})
    for (double H:{.01,.035,.05,.08})
    for (bool Open:{false,true}) Hit(I,Speed,Sign,Air,H,Open);
}
