// StationGesture DATA UTUG [OUTFILE hero|utug tick [station]]. Tick in 120 Hz.
// In frame mode 0..119 is the lift, 120..383 is the separate square shot.
#define P35_PASSENGER_FRAME_LIBRARY
#include "PassengerFrame.cpp"
#include "StationGesture.h"
#include <cassert>
#include <cstdio>

namespace
{
using StationReview::Run;
struct Sample
{
    Vec Phone{},Wrist[2]{};
    float Head=0,Yaw=0;
    Sample(const Run& R,const PosadkaGait::Library& Gait)
    {
        const auto& F=R.Pose;
        float Bones[324]{};
        Gait.Sample(R.Take.Seconds,0,0,0,0,0,0,Bones);
        PosadkaPassenger::Pose(F,Bones);
        Phone={F.X,F.Y,F.Z};
        Head=F.HeadYaw;
        Yaw=F.Yaw;
        for (int I=0;I<2;++I)
            Wrist[I]=PosadkaPassenger::Get(Bones,I ? 11:7).Point({I ? -.1803f:.1803f,.838f,-.005f}).UE(100);
    }
};
float Dist(Vec A,Vec B){return std::sqrt((A+B*(-1)).Size2());}

#ifndef P35_STATION_BASE
void Continuity(bool Utug,int Hz)
{
    using namespace PosadkaStory;
    using namespace PosadkaPassenger;
    Run R(Utug,true);
    auto& C=R.Story;
    float Previous=1,PreviousBrow=1;
    bool Looked=false,Blinked=false,Released=false,Speaking=false;
    for (int Tick=0;Tick<=3*Hz;++Tick)
    {
        if (Tick) C.Advance(1./Hz,{});
        R.Take.Tick(C,Tick ? 1.f/Hz:0.f,0,0);
        const auto F=Compose(C,R.Take);
        assert(F.Utug==Utug && R.Take.Actor==C.Partner());
        assert(F.Close==(10*Tick<19*Hz));
        assert(F.Hold()<=Previous && F.Frown()<=PreviousBrow);
        if (10*Tick==19*Hz) assert(F.Hold()==1 && F.Frown()==1 && !F.Close);
        Previous=F.Hold();
        PreviousBrow=F.Frown();
        const auto Line=PosadkaFace::Story(C,C.Partner(),CurrentLine(C),C.Time,false);
        auto L=PosadkaDuoPose::State{}.Frame(R.Take.Seconds,Utug,true);
        Focus(F,L);
        if (!F.Close) PosadkaFace::SeatEyes(L,Line,Utug,R.Take.Seconds);
        PosadkaFace::PassengerEyes(L,F);
        PosadkaFace::Cue Mouth;
        PosadkaFace::Say(Mouth,CurrentLine(C).Words,float(C.Time),4.f);
        assert(Line.Jaw==Mouth.Jaw && Line.Round==Mouth.Round);
        if (F.Close)
        {
            assert(Line==Mouth && L.Closed==.03f && L.EyeYaw==-.075f);
            if (Line.Jaw>.28f) Speaking=true;
        }
        if (F.Hold()==1 && F.EyeLead>0 && F.HeadYaw==-8.5f && L.EyeYaw<-.075f) Looked=true;
        if (F.Shut>.9f && L.Closed>.9f) Blinked=true;
        if (F.Hold()>0 && F.Hold()<1 && F.Frown()==0) Released=true;
    }
    assert(Speaking && Looked && Blinked && Released && Previous==0 && PreviousBrow==0);
    assert(!Showing(C));
    C.Time=2.13;
    assert(Compose(C,R.Take).Hold()>0);
    C.Caught=false;
    assert(!Showing(C) && Compose(C,R.Take).Hold()==0);
    C.Caught=true;
    C.Lead=C.Partner();
    R.Take.Tick(C,1.f/Hz,0,0);
    const auto Swapped=Compose(C,R.Take);
    assert(!Showing(C) && Swapped.Hold()==0 && Swapped.Utug!=Utug);
    C.Lead=C.StationDriver;
    C.Time=1.3;
    Input Skip;
    Skip.Skip=true;
    C.Advance(1./Hz,Skip);
    R.Take.Tick(C,1.f/Hz,0,0);
    assert(C.Mode==Phase::Choice && !Showing(C));
    assert(Compose(C,R.Take).Hold()==0 && Compose(C,R.Take).Frown()==0);
}
#endif

void Trace(bool U,int Hz,int Stage,const PosadkaGait::Library& Gait)
{
    const bool Square=Stage==2;
    Run R(U,Square);
    R.Step(0,Hz);
    Sample Prev(R,Gait);
    float PhoneStep=0,WristStep=0,HeadStep=0,PanStep=0,First=0,MaxAccel=0;
    Vec Velocity{};
    for (int I=1;I<=3*Hz;++I)
    {
        R.Step(I,Hz,-12.f,-3.f,Stage==1);
        const Sample Now(R,Gait);
        if (!Square && I<Hz)
        {
            if (R.Take.Ready() && First==0) First=I/float(Hz);
            if (I>=Hz/2)
            {
                assert(R.Take.Ready() && std::abs(Now.Yaw+12.f)<.0001f);
                assert(std::abs(Now.Phone.Z-113.f)<.0001f);
            }
        }
        const Vec V=(Now.Phone+Prev.Phone*(-1.f))*float(Hz);
        if (!Square || I*10>=18*Hz)
        {
            PhoneStep=std::max(PhoneStep,Dist(Prev.Phone,Now.Phone));
            for (int K:{0,1}) WristStep=std::max(WristStep,Dist(Prev.Wrist[K],Now.Wrist[K]));
            HeadStep=std::max(HeadStep,std::abs(Now.Head-Prev.Head));
            PanStep=std::max(PanStep,std::abs(Now.Yaw-Prev.Yaw));
            if (Square || I<Hz) MaxAccel=std::max(MaxAccel,Dist(Velocity,V)*Hz*.01f);
        }
        Velocity=V;
        Prev=Now;
    }
    std::printf("%s,%s,%d,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f\n",
        U ? "utug":"hero",Square ? "square":Stage ? "miss":"caught",Hz,First,
        PhoneStep*10,WristStep*10,HeadStep,PanStep,PhoneStep*Hz,WristStep*Hz,MaxAccel);
    std::fflush(stdout);
    if (!Square) assert(First>=.46f && First<.5f && R.Take.Raise()==0.f);
#ifndef P35_STATION_BASE
    assert(PhoneStep*Hz<60.f && WristStep*Hz<90.f && MaxAccel<4.f);
    assert(HeadStep*Hz<110.f && PanStep*Hz<90.f);
#endif
}
}

int main(int argc,char** argv)
try
{
    const bool Station=argc==7 && std::string_view(argv[6])=="station";
    if (argc!=3 && argc!=6 && !Station) return 2;
    PosadkaGait::Library Gait;
    Load(Gait,fs::path(argv[1])/"runtime/hero.gait");
    if (argc==3)
    {
        std::puts("actor,shot,hz,ready_s,phone_step_mm,wrist_step_mm,head_step_deg,pan_step_deg,phone_cm_s,wrist_cm_s,peak_accel_m_s2");
#ifndef P35_STATION_BASE
        for (bool U:{false,true}) for (int Hz:{30,60,120}) Continuity(U,Hz);
#endif
        for (bool U:{false,true}) for (int Stage:{0,1,2})
            for (int Hz:{30,60,120}) Trace(U,Hz,Stage,Gait);
        return 0;
    }
    const bool U=std::string_view(argv[4])=="utug";
    if (!U && std::string_view(argv[4])!="hero") return 2;
    const int Tick=std::stoi(argv[5]);
    if (Tick<0 || Tick>=384) return 2;
    Run R(U,!Station && Tick>=120);
    for (int I=0;I<=Tick;++I) R.Step(I,120);
    Model Rig;
    Load(Rig,fs::path(argv[1+int(U)])/"runtime"/(U ? "utug.rig":"hero.rig"));
    if (PosadkaUtug::IsWitness(Rig)!=U) return 3;
    if (!U && (!PosadkaPortrait::Fit(Rig) || !PosadkaScalp::Fit(Rig))) return 4;
    if (!PosadkaOral::Fit(Rig,U)) return 5;
    const auto& F=R.Pose;
    Save(argv[3],Gait,Rig,&F,R.Take.Seconds,R.Story);
    std::cout<<std::setprecision(9)<<F.X<<' '<<F.Y<<' '<<F.Z<<' '<<F.Pitch<<' '<<F.Yaw<<' '<<F.Roll<<'\n';
    return 0;
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 1;
}
