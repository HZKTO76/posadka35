// За один подшаг обе оси подходят к одной грани. Порядок вызовов датчиков
// различается на зеркальных проездах. Движение задаётся на входе в Step.
#include "BeadRig.h"
#include <iomanip>
#include <iostream>

namespace
{
using namespace BeadTest;
using V=PosadkaDamage::Point;
constexpr double H=.08;
struct PairState
{
    double Front=0.,Rear=0.,Yaw=0.,Roll=0.,Lost=0.,Work=0.;
};

PairState Run(int Id,int S,double Across,double Along,double Spin,double Bank,double Rate,int State)
{
    Rig R(Id,S,0,Impact::Stock);
    auto& D=R.D;
    auto& T=D.Tyres;
    T.RimScale=PosadkaLineup::WheelScale(Id);
    D.Roll=S*Bank; D.Yaw=S*.47; D.YawRate=Spin*S; D.BodyRoll=.5*D.Roll;
    const V F{std::cos(D.Yaw),std::sin(D.Yaw),0.},N=V{-F.Y,F.X,0.}*S;
    const V Entry=F*Along+N*Across;
    D.Vx=Entry.X; D.Vy=Entry.Y;
    const int A=S>0 ? 1 : 0,B=A+2;
    PosadkaDrive::Contact Hub[4]{};
    bool Touch[4]{};
    SideKerb::Surface P[4]{};
    const auto Body=PosadkaLineup::Layout(Id);
    const double Gap=.01*((Body.CenterZ-Body.Extent.Z)*std::cos(Bank)-Body.Extent.Y*std::sin(Bank));
    double Low=0.,High=2.;
    for (int I=A;I<4;I+=2)
    {
        // 0 — штатная, 1 — 20%, 2 — пустая, 3 — обод, 4/5 — один обод.
        const bool Bare=State==3 || (State==4 && I==A) || (State==5 && I==B);
        if (State==1 || State==2 || Bare)
        {
            T.Pierce(I);
            T.Air[I]=State==1 ? .2 : 0.;
            if (Bare) T.Belt[I].Wear=T.Carcass[I].Tear=1.;
        }
        const auto Q=R.Offset(I);
        Hub[I]={Q.X,Q.Y,0.,true};
        Touch[I]=true;
        const double Radius=T.RollingRadius(I,D.Spec.WheelRadius);
        P[I]={F*Q.X+N*(S*Q.Y),{0.,0.,1.},Gap,Radius,0.,Id,{Q.X,Q.Y,0.}};
        const auto Patch=SideKerb::Envelope(Id,.01*R.Arch.Wheel[I].Width,T.RimScale,.01*T.Flange(I),
            false,Bare,Radius,H,0.,0.,1.,.2808*T.RimScale*T.Collapse(I));
        const double Edge=Q.Y*S+Patch.Reach;
        Low=std::max(Low,Edge);
        High=std::min(High,Edge+(Across+Spin*Q.X)*StepTime);
    }
    Check(High>Low && Gap>H+.005,"pair cannot reach a common edge");
    const double Face=.5*(Low+High);
    const auto Trace=[&](V U,V Z,V& X,V& Y)
    {
        if (U.Dot(N)<Face && Z.Dot(N)>=Face && U.Z<H)
        {
            X=U+(Z-U)*((Face-U.Dot(N))/(Z-U).Dot(N)); Y=N*(-1.);
            return true;
        }
        if (U.Z>H && Z.Z<=H && U.Dot(N)>=Face)
        {
            X=U+(Z-U)*((U.Z-H)/(U.Z-Z.Z)); Y={0.,0.,1.};
            return true;
        }
        return false;
    };
    for (int I:{S>0 ? A:B,S>0 ? B:A}) R.Arch.SideSample(D,I,P[I],true,0.,false,Trace);
    const auto& Front=R.Arch.Wheel[A].Kerb;
    const auto& Rear=R.Arch.Wheel[B].Kerb;
    const double TA=Front.Pending.Time,TB=Rear.Pending.Time;
    const double IA=.28+D.MassHeight*D.MassHeight,IB=IA+D.RollArm()*D.RollArm();
    const auto BankEnergy=[&](){return .5*D.Spec.Kg*(IA*D.RollRate*D.RollRate+IB*T.Rate*T.Rate);};
    const auto Energy=[&](){return BankEnergy()+.5*D.Spec.Kg*(D.Vx*D.Vx+D.Vy*D.Vy+1.35*D.YawRate*D.YawRate);};
    (T.Mask ? T.Rate : D.RollRate)=S*Rate;
    const double E0=Energy(),K0=BankEnergy();
    R.Arch.Step(D,Hub,Touch,R.Travel,R.Spin,false);
    const double J=Front.J+Rear.J,L=Front.J*Hub[A].X+Rear.J*Hub[B].X;
    const double Roll=S*(D.RollRate+T.Rate)-Rate,Lost=E0-Energy(),Work=Front.Work+Rear.Work;
    Check(Front.J>0. && Rear.J>0. && TA>0. && TB>0.,"one axle missed the edge");
    Check(((Entry-V{D.Vx,D.Vy,0.})*D.Spec.Kg-N*J).Length()<1.e-7,"wrong total linear impulse");
    Check(std::abs(1.35*D.Spec.Kg*(Spin-S*D.YawRate)-L)<1.e-7,"wrong yaw impulse");
    Check((R.Arch.BeforeHit-N*((Front.J*TA+Rear.J*TB)/D.Spec.Kg)).Length()<1.e-10,"wrong first travel");
    Check(Roll>0. && BankEnergy()-K0<=.1*(J*Across+L*Spin)+1.e-7,"wrong roll torque or budget");
    Check(Work>=0. && Lost>Work,"kinetic energy gain");
    return {Front.J,Rear.J,S*D.YawRate,Roll,Lost,Work};
}
}

int main()
{
    std::cout<<std::setprecision(12)<<"id,state,across,along,yaw_in,bank,rate,front_ns,rear_ns,yaw_out,delta_roll,lost_j,work_j\n";
    for (int Id=0;Id<24;++Id) for (int State=0;State<6;++State)
    for (double Across:{9.,24.}) for (double Along:{-12.,0.,21.}) for (double Spin:{-1.8,0.,1.8})
    for (double Bank:{-.045,0.,.045}) for (double Rate:{-2.,0.,2.})
    {
        const auto A=Run(Id,-1,Across,Along,Spin,Bank,Rate,State),B=Run(Id,1,Across,Along,Spin,Bank,Rate,State);
        BeadTest::Check(std::abs(A.Front-B.Front)+std::abs(A.Rear-B.Rear)+std::abs(A.Yaw-B.Yaw)+
            std::abs(A.Roll-B.Roll)+std::abs(A.Lost-B.Lost)+std::abs(A.Work-B.Work)<1.e-6,"mirror mismatch");
        std::cout<<Id<<','<<State<<','<<Across<<','<<Along<<','<<Spin<<','<<Bank<<','<<Rate<<','
            <<A.Front<<','<<A.Rear<<','<<A.Yaw<<','<<A.Roll<<','<<A.Lost<<','<<A.Work<<'\n';
    }
}
