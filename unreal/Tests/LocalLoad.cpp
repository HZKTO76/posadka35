// Из unreal/ — c++ -std=c++20 -O3 Tests/LocalLoad.cpp -o Saved/LocalLoad
// Saved/LocalLoad > Saved/LocalLoad.csv
// Колесо опирается одно. Эквивалентная масса задаёт отношение нагрузки
// к расчётной грузоподъёмности шины, шаг физики всегда 1/120 с.
#include "LocalStrikeRig.h"
#include <iomanip>
#include <iostream>
#include <limits>
namespace
{
using namespace LocalStrikeRig;
struct Stand
{
    Rig R;
    int I;
    double InitialRadius,Rating,Bias,Phase,Arc;
    bool Touch[4]{};
    PosadkaDrive::Contact H[4]{};
    double Real=0.;
    double P=0.;
    Stand(const Station& S,double Spin,double Speed,double Pressure):R(S.R),I(S.I),InitialRadius(R.D.Spec.WheelRadius),
        Rating(std::clamp(4600.*(InitialRadius/.285)*(InitialRadius/.285)*(R.Arch.Wheel[I].Width/8.9),3300.,7300.)),
        Bias(I<2?R.D.StaticBias():1.-R.D.StaticBias()),Phase(Spin),Arc(Speed*StepTime/InitialRadius),P(Pressure)
    {
        R.D.Vx=Speed; R.D.Tyres.Air[I]=P; Arc/=1.-R.D.Tyres.Collapse(I);
        R.Spin[I]=Phase;
        for(int J=0;J<4;++J)H[J]={R.H[J].X,R.H[J].Y,0.,J==I};
    }
    bool Tick(double Ratio,bool Contact=true)
    {
        auto& D=R.D;
        D.Spec.Kg=2.*Rating*(Ratio*(.43+.57*P))/(PosadkaDrive::Gravity*Bias);
        Real=.5*D.Spec.Kg*PosadkaDrive::Gravity*(I<2?D.StaticBias():1.-D.StaticBias())/Rating/(.43+.57*P);
        Touch[I]=Contact;
        H[I].Hit=Contact;
        R.Arch.Step(D,H,Touch,R.Travel,R.Spin,false);
        R.Spin[I]=std::remainder(R.Spin[I]+Arc,2.*Pi);
        Check(!D.Tyres.Mask || D.Tyres.Mask==(1u<<I),"neighbour failed");
        Check(R.Arch.Wheel[I].Pinch==0. && R.Arch.Wheel[I].Roll==1.,"unexpected jam");
        return D.Tyres.Mask!=0;
    }
    double Wear()const{return R.D.Tyres.Carcass[I].Fatigue;}
    double Site()const{return R.D.Tyres.Carcass[I].Angle;}
};
int Case(int Id,int I,double Speed,double Phase,double Scale,double Air)
{
    Station S(Id,I,0.);
    const double Site=Spot+Phase;
    Check(!S.Hit(4.55*Scale,Phase),"premature primer");
    // Подбираем фазу стенда так, чтобы к исчерпанию ресурса след
    // первого удара находился на стороне, противоположной пятну контакта.
    Stand First(S,Phase,Speed,Air);
    int N=0;
    while (N<16000 && First.Wear()<1.) {First.Tick(2.);++N;}
    Check(N>0 && N<16000,"no overload");
    const double Shift=Site+Pi-Wheelhouse::Down-N*First.Arc;
    Stand W(S,std::remainder(Shift,2.*Pi),Speed,Air);
    const auto Distance=[&](double Site2){return std::abs(std::remainder(Site2-Site,2.*Pi));};
    for(int K=0;K<N;++K)
      Check(!W.Tick(2.),"failure outside the loaded mark");
    Check(W.Wear()>=1. && Distance(W.R.Spin[I]+Wheelhouse::Down)>3.10,"not facing away");
    int Failed=0;
    const auto Try=[&](const char* Mode,double Ratio,bool Contact,int Direction){
        const int Limit=int(std::ceil(4.*Pi/std::abs(W.Arc)));
        int Baseline=-1;
        double Site0=0.;
        for (int Hz:{120,60,30})
        {
            Stand P=W;
            P.Arc*=Direction;
            P.R.D.Vx*=Direction;
            int Break=0;
            double At=0.;
            // Группируем фиксированные шаги, как при разных частотах кадра.
            for (int Frame=0;Frame<Limit && !Break;Frame+=120/Hz)
                for (int J=1;J<=120/Hz && Frame+J<=Limit;++J)
                {
                    const auto Start=P.R.Spin[I]+Wheelhouse::Down;
                    if (!P.Tick(Ratio,Contact)) continue;
                    Check(P.R.D.Tyres.Carcass[I].Cause==PosadkaTyres::Failure::Overload,"wrong failure mode");
                    At=Distance(P.Site())/Degree;
                    const double Delta=std::remainder(P.Site()-Start,2.*Pi);
                    Check(Delta/P.Arc>=-1.e-7 && Delta/P.Arc<=1.+1.e-7,"site outside loaded sweep");
                    Break=Frame+J;
                    break;
                }
            if (Hz==120) {Baseline=Break; Site0=P.Site();}
            Check(Baseline==Break && Site0==P.Site(),"frame-dependent rupture");
            const bool Expect=Contact && Direction && Ratio>1.+1.e-12;
            const bool Pass=Expect ? Break>0 && At<15. : Break==0;
            Failed+=!Pass;
            std::cout<<Id<<','<<I<<','<<Air<<','<<Speed<<','<<Phase<<','<<Hz<<','<<N<<','<<Mode
                     <<','<<P.Real<<','<<Break<<','<<At<<','<<Pass<<'\n';
        }
    };
    Try("airborne",2.,false,1);
    Try("stop",2.,true,0);
    Try("unload",.8,true,1);
    Try("nominal_minus",.999999,true,1);
    Try("nominal",1.,true,1);
    Try("roundoff",std::nextafter(1.,2.),true,1);
    Try("nominal_plus",1.000001,true,1);
    Try("mild",1.125,true,1);
    Try("further",2.,true,1);
    Try("reverse",2.,true,-1);
    return Failed;
}
}
int main()
try
{
    const double Reference=Single(Torp,1);
    std::cout<<std::setprecision(17)<<"id,corner,pressure,speed,phase,hz,sat_step,mode,load_ratio,rupture_step,distance_deg,pass\n";
    int Errors=0;
    for(int Id=0;Id<PosadkaLineup::Count;++Id)for(int I=0;I<4;++I){
        const double Ratio=Single(Id,I)/Reference;
        for (double P:{.5,.65,.7,.8,.9,1.}) for (double V:{-20.,20.})
            for (double Phase:{.35,Pi-.003-Spot}) Errors+=Case(Id,I,V,Phase,Ratio,P);
    }
    std::cerr<<Errors<<" mismatches\n";
    return Errors!=0;
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 2;
}
