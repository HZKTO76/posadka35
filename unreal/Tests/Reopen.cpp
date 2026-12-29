// Из unreal/ — c++ -std=c++20 -O3 Tests/Reopen.cpp -o Saved/Reopen
// Частичный разрыв, второй удар на повёрнутом колесе и ремонт.
// Колесо на стенде, угол между ударами задаётся независимо от потери давления.
#include "LocalStrikeRig.h"
#include "../Source/Posadka35/PosadkaTyreSeat.h"

namespace
{
using namespace LocalStrikeRig;
struct Result
{
    double Tear,Before,After,Drop,Second,Angle;
    int Empty;
    bool operator==(const Result&) const =default;
};

bool Hit(Station& B,double Speed,double Spin,double X,double Z,double Span)
{
    const double C=std::cos(B.Yaw),S=std::sin(B.Yaw);
    const double Width=B.R.Arch.Wheel[B.I].Width*.01;
    const double Y=B.Sign*Width;
    const auto H=B.R.H[B.I];
    return Wheelhouse::StrikeAt(B.R.D,B.I,H,H+Point{C*X-S*Y,S*X+C*Y,Z},
        {B.Sign*S,-B.Sign*C,0.},Width,Speed,Span,Spin,B.Yaw);
}

int Geometry(int Id,int I,double Steer)
{
    Station R(Id,I,Steer);
    const auto& D=R.R.D;
    const double Rim=.01*D.Tyres.Flange(I)*D.Tyres.RimScale;
    const double R0=D.Spec.WheelRadius;
    const double Spin=Pi-.003;
    int Errors=0;
    for (double Sign:{-1.,1.})
    {
        // Центр удара на ступице. Только широкий контакт достаёт резину.
        const auto Probe=[&](double X,double Z,double Span,bool Expected,double Radius)
        {
            Station B=R;
            const bool Changed=Hit(B,12.,Spin,X*Sign,Z,Span);
            const auto& T=B.R.D.Tyres;
            const auto& Cut=T.Carcass[I];
            if (!Expected)
            {
                if (Changed || T.Damaged() || Cut.Fatigue!=0. || T.Bead[I].FlexJ!=0.) ++Errors;
                return;
            }
            // После обратного поворота луч обязан пересечь именно ту часть
            // боковины, которой могла коснуться горизонтальная полоса.
            const double Site=Cut.Angle-Spin;
            if (!Changed || Cut.Tear<=0. || std::abs(Radius*std::sin(Site)-Z)>1.e-8 ||
                std::abs(Radius*std::cos(Site)-X*Sign)>Span+1.e-8 ||
                Sign*std::cos(Site)<0.) ++Errors;
        };
        Probe(.01,0.,.045,false,0.);
        Probe(.01,.90*Rim,.03,false,0.);
        Probe(.01,.08,.25,true,Rim);
        Probe(.50,.12,.42,true,R0);
        Probe(.50,.12,.03,false,0.);
    }
    return Errors;
}

Result Pair(int Id,int I,double Limit,double Phase,double Turn,double Factor,int Hz,bool& Passed)
{
    Station R(Id,I,I<2 ? .32 : 0.);
    auto& D=R.R.D;
    auto& T=D.Tyres;
    const double Radius=.86*D.Spec.WheelRadius;
    const double X=Radius*std::cos(Spot),Z=Radius*std::sin(Spot);
    const double Flange=T.Flange(I);
    const auto& Cut=T.Carcass[I];
    Check(Hit(R,1.02*Limit,Phase,X,Z,.10) && Cut.Tear>=.6 && Cut.Tear<.64,"first cut");
    const auto First=Cut;
    Check(!Hit(R,1.02*Limit,Phase,X,Z,.10) && Cut.Tear==First.Tear,"double count");
    // Та же арка может пройти оба порога Squeeze за один подшаг.
    // Оценка по ходу смятия не должна повторять уже учтённый удар.
    const double Section=Wheelhouse::Section(D,I);
    T.Crush(I,Section+.06,Section,First.Angle);
    Check(Cut.Tear==First.Tear && Cut.Angle==First.Angle && Cut.Cause==First.Cause,"same-step crush");
    int Empty=0;
    double Before=0.,After=0.,Drop=0.;
    for (int Frame=0;Frame<Hz;++Frame) for (int Sub=0;Sub<120/Hz;++Sub)
    {
        const int Step=Frame*(120/Hz)+Sub+1;
        T.Leak(StepTime,0.);
        if (Step==4)
        {
            Before=T.Air[I];
            const auto Response=T.Radial[I];
            Drop=PosadkaTyres::MaterialDrop(T,I);
            const bool Changed=Hit(R,Factor*Limit,Phase+Turn,X,Z,.10);
            Check(Before>.32 && T.Air[I]==Before && T.Radial[I].Stroke==Response.Stroke &&
                T.Radial[I].Rate==Response.Rate && PosadkaTyres::MaterialDrop(T,I)==Drop,"instant collapse");
            Check(Cut.Angle==First.Angle && Cut.Cause==First.Cause && Cut.Tear>=First.Tear &&
                T.Mask==(1u<<I) && !T.Bead[I].Loss(),"moved cut or wrong wheel");
            const bool Close=std::abs(std::remainder(Turn,2.*Pi))<.10;
            const bool Far=std::abs(std::remainder(Turn,2.*Pi))>3.;
            const bool Grew=Cut.Tear>First.Tear,Split=Cut.SecondTear>0.;
            Check(Changed==(Grew || Split),"growth flag");
            Passed=Grew==(Close && Factor>1.) && Split==(Far && Factor>1.);
            if (Split)
                Check(Cut.SecondTear==1. && Cut.SecondCause==PosadkaTyres::Failure::Sidewall &&
                    std::abs(std::remainder(Cut.SecondAngle-First.Angle-Turn,2.*Pi))<1.e-9,"wrong second site");
        }
        if (Step==5) After=T.Air[I];
        if (!Empty && T.Air[I]==0.) Empty=Step;
    }
    Check(Empty && !T.NeedsStep(),"leak not settled");
    const Result Out{Cut.Tear,Before,After,Drop,Cut.SecondTear,Cut.SecondAngle,Empty};
    T.Restore();
    Check(!T.Damaged() && !T.Mask && T.Flange(I)==Flange && Cut.Tear==0. && Cut.Impacts.Peak==0. &&
        Cut.SecondTear==0. && Cut.SecondAngle==0. && Cut.SecondCause==PosadkaTyres::Failure::None &&
        T.Air[I]==1. && T.Collapse(I)==0. && !T.NeedsStep() && !Hit(R,.97*Limit,Phase,X,Z,.10) &&
        !T.Mask && !Cut.Tear,"repair or pressure");
    return Out;
}
}

int main()
try
{
    int Errors=0,Chord=0,Order=0,Count=0;
    std::puts("id,corner,phase_rad,rotation_deg,second_mps,hz,tear,air_before,air_next,drop_cm,empty_tick,pass,second,second_rad");
    for (int Id=0;Id<PosadkaLineup::Count;++Id) for (int I=0;I<4;++I)
    {
        const double Limit=Single(Id,I);
        Chord+=Geometry(Id,I,.32);
        for (double Phase:{.35,Pi-.003-Spot})
        {
            Result Weak{},Near{},Full{},Opposite{};
            for (double Factor:{.50,1.55})
            for (double Shift:{-360.,-180.,-3.75,0.,3.75,7.5,180.,360.})
            {
                Result Reference{};
                for (int Hz:{30,60,120})
                {
                    bool Pass=false;
                    const auto A=Pair(Id,I,Limit,Phase,Shift*Degree,Factor,Hz,Pass);
                    if (Hz==30) Reference=A;
                    else Check(Reference==A,"frame-dependent response");
                    if (!Pass) ++Errors;
                    ++Count;
                    std::printf("%d,%d,%.10f,%.2f,%.9f,%d,%.9f,%.9f,%.9f,%.9f,%d,%d,%.9f,%.12f\n",
                        Id,I,Phase,Shift,Factor*Limit,Hz,A.Tear,A.Before,A.After,A.Drop,A.Empty,int(Pass),A.Second,A.Angle);
                }
                if (Shift==0.) (Factor<1. ? Weak : Full)=Reference;
                if (Shift==180. && Factor>1.) Opposite=Reference;
                if (Shift==3.75 && Factor>1.) Near=Reference;
            }
            if (!(Weak.Tear<Near.Tear && Near.Tear<Full.Tear && Full.Tear==1. &&
                Full.After<Near.After && Near.After<Weak.After && Full.Empty<Weak.Empty &&
                Opposite.Tear==Weak.Tear && Opposite.After<Full.After && Opposite.Empty<Full.Empty)) ++Order;
        }
    }
    std::fprintf(stderr,"repeats %d, response errors %d, order errors %d, contact errors %d of %d\n",
        Count,Errors,Order,Chord,40*PosadkaLineup::Count);
    return Errors || Order || Chord || std::ferror(stdout);
}
catch (const std::exception& E)
{
    std::fprintf(stderr,"%s\n",E.what());
    return 2;
}
