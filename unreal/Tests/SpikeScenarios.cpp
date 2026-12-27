// Из unreal/ — c++ -O2 -std=c++20 Tests/SpikeScenarios.cpp -o Saved/SpikeScenarios
// ./Saved/SpikeScenarios > Docs/SpikeRuns.csv
// Шасси 2114 на ровной площадке. Физика 120 Гц, измерение контакта по кадрам.
// Сопоставление со SpikeRun.cpp — та же точка старта, передача, колея и шины.
#include "../Source/Posadka35/PosadkaLineup.h"
#include "../Source/Posadka35/PosadkaRoadblock.h"
#include <cassert>
#include <cstdio>
#include <numbers>

namespace
{
using namespace PosadkaRoadblock;
using PosadkaDrive::StepTime;
using PosadkaDrive::State;
using PosadkaDrive::Contact;
using PosadkaDrive::Road;
constexpr int Model=PosadkaLineup::Torp;
constexpr double ToDegrees=180./std::numbers::pi;

// В момент встречи лента уже движется. Четыре независимых следа в разных
// местах, остальные три шины всякий раз проходят вне кончиков игл.
void Sweep(int FPS)
{
    for (int I=0;I<4;++I)
    {
        const double U=(.2+I*.07)/ThrowTime;
        const double Y=Tip(14+I,U*(2.-U)).Y;
        for (double Gap:{0.,.04,.3})
        {
            Block B;
            B.Path=0;
            PosadkaTyres::Damage Tyres;
            for (int Frame=0;Frame<=FPS;++Frame)
            {
                const double Time=double(Frame)/FPS;
                const double F=std::min(1.,Time/ThrowTime);
                B.PreviousReach=B.Reach;
                B.Reach=F*(2.-F);
                for(int J=0;J<4;++J)
                {
                    const double X=StripX+31.*(Time-U*ThrowTime);
                    if (!B.Crossed(J,{X,J==I ? Y : EndY-.5,Gap==0.,Gap})) continue;
                    assert(I==J && B.Reach>.22 && B.Reach<1.);
                    Tyres.Pierce(J);
                }
            }
            assert(Tyres.Mask==(Gap>.2 ? 0u : 1u<<I));
            B.Reset();
            assert(!B.Active() && !B.Reach && !B.PreviousReach);
            for(const auto& W:B.Wheels) assert(!W.Ground && W.Clearance<0.);
        }
    }
}

enum Trial { ClearLane,Partial,Brake,Turn,SlowTurn,IntactTurn };
constexpr const char* Names[]={"bypass","partial","brake","turn","slow_turn","intact_turn"};

struct Report
{
    double Hit=-1,Rear=-1,Flip=-1,Speed=0,Peak=0,Trip=0,Path=0,AtBrake=0;
    int Impacts=0;
    bool operator==(const Report&) const=default;
};

Report Pass(Trial Test,int FPS,int Wet,bool Log)
{
    const bool Clear=Test==ClearLane || Test==IntactTurn;
    State D;
    D.Spec=PosadkaLineup::Cars[Model].Spec;
    D.HalfTrack=.01*PosadkaLineup::Hub(1,Model).Y;
    D.RearHalfTrack=.01*PosadkaLineup::Hub(3,Model).Y;
    D.Gear=5;
    D.Vx=(Test==SlowTurn ? 55. : 138.)/3.6;
    D.SetRoadWetness(Wet,true);
    D.Tyres.SetRim(0,2);
    D.Tyres.SetRim(1,2);
    Contact Wheels[4];
    for (int I=0;I<4;++I)
    {
        const auto H=PosadkaLineup::Hub(I,Model);
        Wheels[I]={.01*H.X,.01*H.Y,0,true};
    }
    PosadkaPursuit::Chase Police;
    Police.SetStars(3);
    Police.InSight=true;
    Flow Roads;
    Roads.Roads.push_back({{{-400,0,15,0},{800,0,15,1200}},{},1200,false});
    Block B;
    B.Path=0;
    B.Along=400.;
    double X=-98,Y=Clear ? -3.05 : -1.73,Z=0.;
    int Reference=-1;
    Report R;
    const int Stride=120/FPS;
    for(int K=0;K<1140;++K)
    {
        const double T=K*StepTime;
        const unsigned Previous=D.Tyres.Mask;
        if (K%Stride==0)
        {
            const Occupant Driver{X,Y,D.Yaw,D.Vx,D.Vy,false};
            B.Advance(1./FPS,Roads,Police,Driver,[](const Pose&){return false;},Wet);
            const double C=std::cos(D.Yaw),S=std::sin(D.Yaw);
            for(int I=0;I<4;++I)
            {
                const auto W=Wheels[I];
                const double Axle=X+W.X*C-W.Y*S;
                if (I==1 && Reference<0 && Axle>=StripX-.094) Reference=K;
                if (B.Crossed(I,{Axle,Y+W.X*S+W.Y*C,!D.Tyres.Overturned}))
                    D.Tyres.Pierce(I);
            }
            if (D.Tyres.Mask!=Previous)
            {
                if (!Previous) { assert(D.Tyres.Mask==2); R.Hit=T; Reference=K; }
                else { assert(D.Tyres.Mask==10); R.Rear=T; }
            }
        }
        const bool React=Reference>=0 && K-Reference>90;
        const bool Lock=React && (Test==Turn || Test==SlowTurn || Test==IntactTurn);
        const bool Stop=React && Test==Brake && D.Forward()>.1;
        if (Stop && !R.AtBrake) R.AtBrake=R.Path;
        for(int I=0;I<4;++I) Wheels[I].Height=-D.Tyres.Collapse(I)*D.Spec.WheelRadius;
        const auto Prior=D.Tyres.Air;
        D.Advance({Stop ? -1. : 0., Lock ? -1. : 0.},Road(Wheels,D.Pitch,D.Roll),Z);
        R.Speed=std::hypot(D.Vx,D.Vy)*3.6;
        R.Path+=R.Speed/3.6*StepTime;
        R.Peak=std::max(R.Peak,std::abs(D.Tyres.Angle)*ToDegrees);
        R.Trip=std::max(R.Trip,std::abs(D.Tyres.Trip));
        if (D.Tyres.Impact>0.) ++R.Impacts;
        const bool Tipped=D.Tyres.Overturned && R.Flip<0.;
        if (Tipped) { R.Flip=T; assert(Lock && D.Tyres.Flat(1)>.56 && R.Trip>0.); }
        for(int I=0;I<4;++I)
        {
            const double Air=D.Tyres.Air[I];
            assert(Air>=0. && Air<=Prior[I] && D.Tyres.Grip(I)>0.);
            if (!(D.Tyres.Mask&(1u<<I))) assert(Air==1. && D.Tyres.Grip(I)==1.);
        }
        const Pose From{X,Y,D.Yaw};
        X+=D.Vx*StepTime;
        Y+=D.Vy*StepTime;
        assert(std::isfinite(X+Y+Z+D.Yaw+D.Tyres.Angle));
        assert(!B.Barrier(From,{X,Y,D.Yaw}));
        // Показания в конце шага, включая момент каждого нового контакта.
        if (Log && ((K+1)%12==0 || Previous!=D.Tyres.Mask || Tipped || D.Tyres.Impact>0.))
            std::printf("%s,%d,%d,%.5f,%.3f,%.3f,%.3f,%u,%.4f,%.4f,%.4f,%.4f,%.4f,%.3f,%.3f,%.3f,%.3f,%d\n",
                Names[Test],FPS,Wet,T+StepTime,X,Y,R.Speed,D.Tyres.Mask,
                D.Tyres.Air[0],D.Tyres.Air[1],D.Tyres.Air[2],D.Tyres.Air[3],
                D.SurfaceGrip()*D.Tyres.Grip(1),D.Steer*ToDegrees,D.Tyres.Trip,D.Tyres.Angle*ToDegrees,
                D.Tyres.Impact,int(D.Braking));
    }
    assert(D.Tyres.Mask==(Clear ? 0u : 10u));
    if (!Clear) assert(R.Hit>0 && R.Rear>R.Hit && R.Rear-R.Hit<.3 && D.Tyres.Grip(1)<.22);
    if (Test!=SlowTurn) assert(!B.Active());
    if (Test==Brake) assert(R.AtBrake>0 && R.Speed<.5 && R.Trip==0.);
    if (Test==SlowTurn) assert(R.Trip>0);
    if (Test==IntactTurn) assert(Reference>0 && R.Trip==0.);

    if (Test!=Turn) assert(R.Flip<0 && R.Impacts==0);
    if (Test==Turn) assert(R.Impacts==2 && R.Peak>179. && R.Flip>R.Rear);
    // Сброс состояния шины с сохранением размера обода, как в APosadkaCar::Repair.
    const auto Rims=D.Tyres.RimRadius;
    D.Tyres={};
    D.Tyres.RimRadius=Rims;
    assert(!D.Tyres.Mask && !D.Tyres.Overturned && D.Tyres.Angle==0.);
    for(double Air:D.Tyres.Air) assert(Air==1.);
    assert(D.Tyres.RimRadius[0]>0 && D.Tyres.RimRadius==Rims);
    Police.SetStars(2);
    B.Advance(1./FPS,Roads,Police,{X,Y,D.Yaw,D.Vx,D.Vy,false},[](const Pose&){return false;},Wet);
    assert(!B.Active() && !B.Wait && !B.Reach);
    Police.Reset();
    assert(!Police.Stars);
    return R;
}
}

int main()
{
    std::puts("trial,fps,wet,s,x_m,y_m,kmh,mask,fl,fr,rl,rr,fr_grip,steer_deg,trip,roll_deg,impact,braking");
    Report Dry[6]{},Current[6]{};
    for (int Wet:{0,1}) for(auto Test:{ClearLane,Partial,Brake,Turn,SlowTurn,IntactTurn})
    {
        for (int FPS:{120,60,30})
        {
            const auto R=Pass(Test,FPS,Wet,FPS==120 && Test<=Turn);
            const auto Repeat=Pass(Test,FPS,Wet,false);
            assert(R==Repeat);
            if (FPS==120) Current[Test]=R;
            const auto& Baseline=Current[Test];
            // Погрешность выбора кадра контакта не должна менять исход заезда.
            const double Tick=1./FPS+1e-8;
            assert(std::abs(R.Hit-Baseline.Hit)<=Tick && std::abs(R.Rear-Baseline.Rear)<=Tick);
            assert(std::abs(R.Flip-Baseline.Flip)<=Tick && R.Impacts==Baseline.Impacts);
            assert(std::abs(R.Speed-Baseline.Speed)<.5 && std::abs(R.Path-Baseline.Path)<1.);
            if (Test==Partial) assert(R.Speed+10.<Current[ClearLane].Speed);
            if (!Wet) Dry[Test]=Baseline;
            else if (Test==Brake) assert(R.Path-R.AtBrake>Dry[Brake].Path-Dry[Brake].AtBrake+10.);
            else if (Test==Turn) assert(R.Trip<Dry[Turn].Trip && R.Flip>Dry[Turn].Flip);
            std::fprintf(stderr,"%-12s %3d wet=%d FR=%6.3f RR=%6.3f v=%6.2f trip=%6.3f roll=%6.2f flip=%6.3f hits=%d path=%6.2f brake=%6.2f\n",
                Names[Test],FPS,Wet,R.Hit,R.Rear,R.Speed,R.Trip,R.Peak,R.Flip,R.Impacts,R.Path,Test==Brake ? R.Path-R.AtBrake : 0.);
        }
    }
    for(int FPS:{30,60,120}) Sweep(FPS);
}
