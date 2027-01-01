// Из unreal/ — c++ -std=c++20 -O2 -UNDEBUG Tests/StationExchange.cpp -o StationExchange
// Для кадра DATA UTUG FILE hero|utug caught|miss before|after TICK seat|drive|grip|transfer [steer_rad] или lever weight. Для возврата release [вес угол]...
// В обоих вызовах указывается пассажир. Нулевая отметка соответствует исходу.
#define P35_PASSENGER_FRAME_LIBRARY
#include "PassengerFrame.cpp"
#include "StationExchange.h"

namespace
{
using namespace DriverReview;

// Компонент получает базовый хват и мимику той же реплики. Поворот
// головы не должен задевать ни артикуляцию, ни кости кистей.
void Exact(const PassengerRun& R)
{
    const auto& F=R.Pose;
    const auto& C=R.LineNow;
    auto P=F;
    P.HeadYaw=R.Base.HeadYaw;
    P.HeadPitch=R.Base.HeadPitch;
    P.Glance=R.Base.Glance;
    P.EyeLead=R.Base.EyeLead;
    P.Shut=R.Base.Shut;
    assert(P==R.Base && F.Utug==(R.C.Partner()==Hero::Utyug));
    assert(C.Jaw==R.Original.Jaw && C.Round==R.Original.Round);
    assert(F.Shut>=0 && F.Shut<=1 && C.Downturn>=0 && C.Downturn<=1);
    assert(std::abs(C.Brow)<=1 && C.Tension>=0 && C.Tension<=1);
}

void CheckSeat(bool U,Route Way,int Hz,float Yaw)
{
    PassengerRun R(U,Way,Hz,Yaw);
    const auto Saved=R.C.Encode();
    const bool HasReply=R.Talk.Words()!=nullptr;
    assert(R.Talk.AfterAttempt()==HasReply);
    assert(R.Pose==R.Base && R.LineNow==R.Original);
    const bool Got=R.C.Caught;
    const int Duration=HasReply ? 7*Hz:2*Hz;
    auto Prev=R.Pose;
    float First=0,Listen=0,Shift=0,Peak=0,MinEyes=0;
    int Extra=0,Voiced=0;
    bool Lead=false,Head=false,Closed=false;
    for (int I=0;I<=Duration;++I)
    {
        if (I) R.Next();
        Exact(R);
        const auto& F=R.Pose;
        auto L=PosadkaDuoPose::State{}.Frame(R.Phone.Seconds,U,true);
        PosadkaPassenger::Focus(F,L);
        PosadkaFace::SeatEyes(L,R.LineNow,U,R.Phone.Seconds);
        PosadkaFace::PassengerEyes(L,F);
        MinEyes=std::min(MinEyes,L.EyeYaw);
        if (HasReply)
        {
            assert(R.Changed);
            Extra+=R.Idle;
            if (I<Duration)
            {
                assert(R.Talk.Speaker()==(I*2<7*Hz ? R.C.Partner():R.C.Lead));
                if (I*2>=7*Hz) assert(R.LineNow.Jaw==0 && R.LineNow.Round==0);
                Voiced+=R.LineNow.Jaw>.09f;
            }
            if (F.HeadYaw<R.Base.HeadYaw-4.f) Head=true;
            if (L.EyeYaw<-.117f && !Head) Lead=true;
            if (I<Hz*3) First=std::min(First,F.HeadYaw);
            if (I>=Hz*4) Listen=std::min(Listen,F.HeadYaw);
            if (I>Hz*2 && F.Shut>.90f && L.Closed>.9f) Closed=true;
            if (!Got && I*4<=3*Hz) assert(F.HeadYaw==R.Base.HeadYaw);
            if (I==Hz/2 && Got) assert(R.Reaction.Apply(R.C,R.Line()).DriverYaw>6.f && F.HeadYaw<-7.f);
        }
        else assert(R.Pose==R.Base && R.LineNow==R.Original);
        const float Speed=std::abs(F.HeadYaw-Prev.HeadYaw)*Hz;
        const float Pitch=std::abs(F.HeadPitch-Prev.HeadPitch)*Hz;
        Peak=std::max(Peak,Speed);
        Shift=std::max(Shift,Pitch);
        Prev=F;
    }
    if (HasReply)
    {
        assert(Lead && Head && Closed && First<-23.f && Listen<-29.f && Voiced>Hz/4);
        assert(Extra>0 && MinEyes>-.25f);
    }
    assert(!R.Talk.Words() && R.LineNow==PosadkaFace::Cue{} && R.Pose==R.Base);
    assert(Saved==R.C.Encode() && Peak<110.f && Shift<60.f);
    std::cout<<(U ? "utug":"hero")<<','<<int(Way)<<','<<Hz<<','<<Yaw<<','<<First<<','<<Listen<<','
             <<MinEyes<<','<<Peak<<','<<Shift<<','<<Extra<<','<<Voiced<<'\n';
}

void Interruption(bool U,int Hz)
{
    PassengerRun R(U,Route::Caught,Hz);
    for (int I=0;I<Hz;++I) R.Next();
    assert(R.Pose.HeadYaw<-23.f);
    R.Talk.StopTalking();
    for (int I=0;I<Hz/2;++I)
    {
        const auto Last=R.Pose;
        R.Next();
        assert(R.LineNow.Jaw==0 && std::abs(R.Pose.HeadYaw-Last.HeadYaw)*Hz<110.f);
    }
    assert(R.Pose==R.Base);
    // Полная первая реплика после успешной передачи ключей, затем
    // повторное переключение. Старый жест и показ снимка не возвращаются.
    assert(R.C.Swap(0,true,true));
    R.Talk.Tick(R.C,R.Dt,true,true);
    R.Sample();
    assert(!R.Talk.AfterAttempt() && R.Talk.Words() && R.Talk.Speaker()==R.C.Partner());
    assert(R.Pose==R.Base && R.Pose.Utug!=U && !R.Phone.Pause);
    for (int I=0;I<Hz;++I) R.Next();
    assert(R.Pose.HeadYaw<-29.f && !R.Talk.ShowPhoto());
    auto Cut=R;
    Cut.C.Mode=Phase::Scene;
    Cut.C.Lead=Cut.C.StationDriver;
    Cut.C.Time=.5;
    Cut.Talk.StopTalking();
    Cut.Sample();
    assert(Cut.Pose.Close && Cut.Pose==Cut.Base);
    assert(R.C.Swap(0,true,true));
    R.Talk.Tick(R.C,R.Dt,true,true);
    R.Sample();
    assert(R.Pose==R.Base && R.Pose.Utug==U && !R.Talk.Words());
}

void Run()
{
    std::cout<<"passenger,route,hz,aim_deg,first_yaw_deg,listen_yaw_deg,min_eye_rad,peak_yaw_dps,peak_pitch_dps,extra_frames,voiced_frames\n";
    for (bool U:{false,true}) for (int Hz:{30,60,120})
    {
        for (auto Way:{Route::Caught,Route::Miss,Route::Tripod,Route::Release,Route::Timeout,
                       Route::Skip,Route::Blocked,Route::Rolling,Route::Second,Route::Bypass})
            for (float Yaw:{-18.f,-12.f,18.f}) CheckSeat(U,Way,Hz,Yaw);
        Interruption(U,Hz);
    }
}

int Export(int Count,char** Arg,float Steer)
{
    const bool U=std::string_view(Arg[4])=="utug";
    const bool Miss=std::string_view(Arg[5])=="miss";
    const bool After=std::string_view(Arg[6])=="after";
    const auto Tick=std::stoi(Arg[7]);
    const std::string_view Role=Arg[8];
    const bool Seat=Role=="seat";
    const bool Pull=Role=="lever";
    const bool Solo=Role=="solo";
    const bool Release=Role=="release";
    const bool Sequence=Role=="track" || Solo || Release;
    float Weight=Solo ? 1.f:Pull ? Steer:0.f;
    if (Count>10 && !Sequence) return 2;
    const bool Transfer=Role=="transfer" || Sequence || Pull;
    const bool SteeringGrip=Role=="grip" || Transfer;
    if ((!U && std::string_view(Arg[4])!="hero") || (!Miss && std::string_view(Arg[5])!="caught") ||
        (!After && std::string_view(Arg[6])!="before") || (!Seat && !SteeringGrip && Role!="drive") ||
        Tick<0 || Tick>840 || !std::isfinite(Steer) || (Pull ? Steer<0 || Steer>1 : std::abs(Steer)>.74f) || (Seat && Steer!=0)) return 2;
    PassengerRun R(U,Miss ? Route::Miss:Route::Caught,120);
    for (int I=0;I<Tick;++I) R.Next();
    const bool Actor=Seat ? U:!U;
    PosadkaGait::Library Gait;
    Load(Gait,fs::path(Arg[1])/"runtime/hero.gait");
    Model Rig;
    Load(Rig,fs::path(Arg[1+int(Actor)])/"runtime"/(Actor ? "utug.rig":"hero.rig"));
    if (PosadkaUtug::IsWitness(Rig)!=Actor) return 3;
    if (!Actor && (!PosadkaPortrait::Fit(Rig) || !PosadkaScalp::Fit(Rig))) return 4;
    if (!PosadkaOral::Fit(Rig,Actor)) return 5;
    const auto& Grip=After ? R.Pose:R.Previous;
    const auto Driver=R.Reaction.Apply(R.C,R.Line());
    const auto& Line=Seat ? (After ? R.LineNow:R.Last):Driver;
    const float Clock=Seat ? (After ? R.Phone.Seconds:R.LastTime):float(R.Steps+Tick)/120.f;
    // track и solo принимают все отсчёты движения через 1/120 с.
    // При solo к его началу правая рука уже подняла рычаг.
    PosadkaTransfer::Feed Feed;
    if (Sequence)
    {
        if (Count<10 || (Release && (Count-9)%2)) return 2;
        for (int I=9;I<Count;++I)
        {
            if (Release)
            {
                Weight=std::stof(Arg[I++]);
                if (!std::isfinite(Weight) || Weight<0.f || Weight>1.f) return 2;
            }
            const float Angle=std::stof(Arg[I]);
            if (!std::isfinite(Angle) || std::abs(Angle)>.74f) return 2;
#ifdef P35_BEFORE
            Feed.Step(3.2f*Angle,Actor);
#else
            Feed.Step(3.2f*Angle,Actor,PosadkaBrakePose::Movement(Weight,true).Hand);
#endif
        }
    }
    else if (Transfer) Feed.Current=PosadkaTransfer::Frame(Pull ? 0.f:3.2f*Steer,Actor);
    Save(Arg[3],Gait,Rig,Seat ? &Grip:nullptr,Clock,R.C,&Line,SteeringGrip,Pull ? 0.f:Steer,Weight,
         Transfer ? &Feed.Current:nullptr);
    if (Pull)
    {
        const PosadkaBrakePose::Movement Move(Steer,true);
        constexpr auto Axis=PosadkaBrakePose::Pivot;
        std::cout<<std::setprecision(9)<<Move.Angle<<' '<<Axis.X<<' '<<Axis.Y<<' '<<Axis.Z<<" 0 0"<<std::endl;
        return 0;
    }
    std::cout<<std::setprecision(9)<<Grip.X<<' '<<Grip.Y<<' '<<Grip.Z<<' '
             <<Grip.Pitch<<' '<<Grip.Yaw<<' '<<Grip.Roll<<'\n';
    return 0;
}
}

int main(int argc,char** argv)
try
{
    if (argc==1) {Run();return 0;}
    if (argc>=9) return Export(argc,argv,argc>=10 ? std::stof(argv[argc-1]):0.f);
    return 2;
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 1;
}
