// Прямое повторное попадание в спущенную шину и нагрузка от скольжения.
// Из unreal — c++ -O2 -std=c++20 Tests/TyreBead.cpp -o Saved/TyreBead
// Saved/TyreBead >Saved/stand.csv
#include "../Source/Posadka35/PosadkaWheelhouse.h"
#include "../Source/Posadka35/PosadkaTyreSeat.h"
#include <cstdio>
#include <stdexcept>

namespace
{
using namespace PosadkaDamage;
using PosadkaDrive::StepTime;
using PosadkaTyres::BeadSeat;
constexpr double Pi=BeadSeat::Pi;
void Check(bool Result,const char* Reason)
{
    if (!Result) throw std::runtime_error(Reason);
}

struct Stand
{
    PosadkaDrive::State D;
    Stand()
    {
        D.Spec=PosadkaLineup::Cars[3].Spec;
        for (int I=0;I<2;++I) D.Tyres.SetRim(I,2);
    }
    bool Impact(int I,double Speed,double Angle,double Spin=0.)
    {
        const double Side=I%2 ? 1. : -1.;
        constexpr double Width=.0825;
        const auto Hub=StockHub(3,I)*.01;
        const auto Site=Hub+Point{.24*std::cos(Angle),Side*Width,.24*std::sin(Angle)};
        return Wheelhouse::StrikeAt(D,I,Hub,Site,{0.,-Side,0.},Width,Speed,.08,Spin,0.);
    }
    void Record(int Tick,const char* Phase)
    {
        const auto& T=D.Tyres;
        const auto& B=T.Bead[1];
        const auto Drop=PosadkaTyres::MaterialDrop(T,1);
        const double Z=28.08+PosadkaTyres::StandTravel(D,Drop,0.);
        std::printf("%s,%d,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g\n",
                    Phase,Tick,Tick*StepTime,T.Air[1],T.Grip(1),Drop,Z,T.Carcass[1].Tear,T.Carcass[1].Angle,
                    T.Flange(1),B.Shift,B.Angle,B.Arc);
    }
};

void Sidewall()
{
    Stand S;
    auto& T=S.D.Tyres;
    const auto& B=T.Bead[1];
    S.Record(0,"rest");
    Check(S.Impact(1,10.,.70) && T.Carcass[1].Tear==1. && !B.Shift,"first contact");
    for (int K=0;K<12;++K)
    {
        S.Record(K,"leak");
        T.Leak(StepTime,0.);
    }
    const auto Before=T;
    S.Record(12,"flat");
    Check(!T.Air[1] && !T.Leaking() && !B.Shift,"pressure alone dislodged tyre");
    Check(S.Impact(1,5.,-.68),"second contact");
    S.Record(12,"released");
    Check(T.Mask==2 && T.Air==Before.Air && T.Carcass[1].Angle==Before.Carcass[1].Angle &&
          std::abs(B.Angle+.68)<1.e-7 && B.Shift==1. && B.Arc==.52,"sidewall and bead confused");
    Check(T.Grip(1)<Before.Grip(1) && T.Grip(0)==1. && T.Grip(1)>0.,"lost retention should reduce grip");
    for (const double Speed:{-15.,15.})
    {
        const auto L=T.Loss(Speed,.70,.68,1.,1.);
        Check(L.Drag*Speed>0. && L.Torque*Speed>0. &&
              std::abs(L.Drag)>std::abs(Before.Loss(Speed,.70,.68,1.,1.).Drag),"rolling resistance sign");
    }
    const auto Saved=T;
    T={};
    Check(!T.Damaged() && !B.Shift && !B.Angle && !B.Arc && !B.FlexJ && T.Grip(1)==1.,"repair");
    T=Saved;
    Check(B.Shift==1. && B.Arc==.52 && !T.Leaking(),"restore");
    for (int I=0;I<4;++I)
    {
        Stand A;
        auto& V=A.D.Tyres;
        V.Pierce(I);
        V.Air[I]=.09;
        const auto& E=V.Bead[I];
        Check(!A.Impact(I,2.,-.7) && !E.Shift,"contact too small");
        Check(A.Impact(I,9.,2.8,1.7) && E.Shift==(I%2 ? 1. : -1.),"wrong side");
        Check(std::abs(E.Angle-std::remainder(4.5,2.*Pi))<1.e-6,"spin phase");
        Check(V.Mask==(1u<<I),"opposite wheel");
        for (int K=0;K<20;++K) V.Leak(StepTime,0.);
        Check(!V.Air[I] && !V.Leaking(),"not venting");
    }
}

void Friction()
{
    for (const double Side:{1.,-1.})
    for (const double Direction:{1.,-1.})
    {
        BeadSeat B;
        double Spin=Pi-.24;
        constexpr double Width=.165;
        const auto Step=[&](double Slip,double Load,double Limit,double Drag,double Pressure)
        {
            const double Sweep=Direction*.26;
            const auto Result=B.Scrub(StepTime,Direction*19.,Slip,Load,Limit,Drag,Width,Pressure,Spin,Sweep);
            Spin=std::remainder(Spin+Sweep,2.*Pi);
            return Result;
        };
        for (int K=0;K<720;++K)
        {
            Check(!Step(0.,3600.,760.,0.,0.),"straight travel");
            Check(!Step(Side*6.,0.,760.,0.,0.),"no support");
            Check(!Step(Side*6.,3600.,760.,760.,0.),"longitudinal grip spent twice");
            Check(!Step(Side*6.,3600.,3400.,0.,1.),"inflated");
            Check(!Step(Side*.4,3600.,760.,0.,0.),"low slip");
        }
        Check(!B.Shift && !B.FlexJ,"preload");
        Check(!Step(Side*6.,3600.,760.,0.,0.) && B.FlexJ*Side>0.,"elastic response");
        for (int K=0;K<120;++K) Step(0.,0.,0.,0.,0.);
        Check(std::abs(B.FlexJ)<1.e-8 && B.Shift==0.,"unloading");
        for (int K=0;K<120;++K)
        {
            const auto Old=B;
            Step(Side*6.,3600.,760.,0.,0.);
            Check(B.Arc>=Old.Arc && B.Arc<=Pi && std::abs(B.Angle)<=Pi &&
                  std::abs(B.Shift)<=1. && Side*B.Shift>=Side*Old.Shift,"nonmonotonic release");
            if (Old.Arc>0.)
                Check(std::abs(std::remainder(B.Angle-Old.Angle-Direction*(B.Arc-Old.Arc),2.*Pi))<1.e-8,
                      "trailing edge slid along rim");
        }
        Check(B.Shift==Side && B.Arc==Pi,"rolling unseat");
        const auto Saved=B;
        for (int J=0;J<180;++J) Step(-Side*7.,3600.,760.,0.,0.);
        Check(Saved.Shift==B.Shift && Saved.Angle==B.Angle && Saved.Arc==B.Arc,"reversal changed side");
    }
}
}
int main()
{
    std::puts("stage,tick,time_s,pressure,grip,drop_cm,hub_z_cm,tear,tear_angle_rad,flange_cm,bead_shift,bead_angle_rad,bead_half_arc_rad");
    Sidewall();
    Friction();
    std::fprintf(stderr,"TyreBead OK, 4 corners, two sides and directions, leak, repair, rotation and grip budget\n");
}
