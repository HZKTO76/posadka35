// c++ -std=c++20 -O2 -UNDEBUG Tests/StationDriver.cpp -o StationDriver
// CSV without arguments. Single frame DATA UTUG FILE hero|utug caught|miss before|after TICK
#define P35_PASSENGER_FRAME_LIBRARY
#include "PassengerFrame.cpp"
#include "StationDriver.h"

namespace
{
using namespace DriverReview;
using FaceCue=PosadkaFace::Cue;

void Check(bool U,Route Way,int Hz)
{
    DriverRun R(U,Way,Hz),Reference(U,Way,30);
    float Head=0,Nod=0,Speed=0,Deviation=0;
    const auto Saved=R.C.Encode();
    Campaign Reloaded;
    const bool Read=Reloaded.Decode(Saved.data(),Saved.size());
    assert(Read && PosadkaFace::StationReaction{}.Apply(Reloaded,{})==FaceCue{});
    const bool Skip=Way==Route::Skip || Way==Route::Bypass;
    assert(R.Face()==(Skip ? FaceCue{}:R.Prior));
    float Turn=0,Pressure=0,Rate=0,PeakBrow=0;
    auto Last=R.Face();
    for (int I=0;I<=Hz*3/2;++I)
    {
        if (I) R.Step(Way==Route::Rolling ? 12.:0.);
        const auto F=R.Face();
        auto Other=R.C;
        Other.Lead=Other.Partner();
        assert(R.Reaction.Apply(Other,{})==FaceCue{});
        Other=R.C;
        Other.Mode=Phase::Scene;
        assert(R.Reaction.Apply(Other,{})==FaceCue{});
        FaceCue Word;
        PosadkaFace::Say(Word,"Ты номер успел снять?",float(I)/Hz,1.5f);
        const auto Mouth=R.Reaction.Apply(R.C,Word);
        assert(Word.Jaw==Mouth.Jaw && Word.Round==Mouth.Round);
        assert(F.Tension>=0 && F.Tension<=1 && F.Squint>=0 && F.Squint<=1 &&
               F.Downturn>=0 && F.Downturn<=1 && std::abs(F.Brow)<=1);
        if (Skip) assert(F==FaceCue{});
        if (R.C.Place==Stop::Station) assert(F.Brow<=R.Prior.Brow && !F.Glance && !F.Downturn);
        if (R.C.Place==Stop::Paint) assert(!F.Glance && F.Pitch>=0 && !F.DriverYaw);
        Turn=std::max(Turn,F.Glance);
        Pressure=std::max(Pressure,F.Downturn);
        PeakBrow=std::max(PeakBrow,F.Brow);
        Rate=std::max(Rate,Hz*std::max({std::abs(F.Brow-Last.Brow),std::abs(F.Tension-Last.Tension),
            std::abs(F.Glance-Last.Glance),std::abs(F.Downturn-Last.Downturn)}));
        Head=std::max(Head,F.DriverYaw);
        Nod=std::max(Nod,-F.DriverPitch);
        Speed=std::max(Speed,Hz*std::hypot(F.DriverYaw-Last.DriverYaw,F.DriverPitch-Last.DriverPitch));
        if (I%(Hz/30)==0)
        {
            if (I) Reference.Step(Way==Route::Rolling ? 12.:0.);
            const auto A=Reference.Reaction.Apply(Reference.C,Reference.Line());
            const auto B=R.Reaction.Apply(R.C,R.Line());
            Deviation=std::max({Deviation,std::abs(A.DriverYaw-B.DriverYaw),std::abs(A.DriverPitch-B.DriverPitch)});
            assert(std::abs(A.Glance-B.Glance)<.00001f && std::abs(A.Brow-B.Brow)<.00001f);
        }
        Last=F;
        if (I>=Hz*11/10) assert(F==FaceCue{});
    }
    assert(Deviation<.0001f && Speed<75.f);
    assert(Head==(R.C.Caught ? (U ? 8.f:10.f):0.f));
    assert(Rate<5.f && Last==FaceCue{} && Saved==R.C.Encode());
    const bool Dialog=R.C.Caught || (R.C.Place==Stop::Paint && !Skip);
    assert(bool(R.Talk.Words())==Dialog);
    int Replies=0;
    for (int I=0;I<6*Hz;++I)
    {
        const auto Line=R.Line();
        assert(R.Reaction.Apply(R.C,Line)==Line);
        if (Line.Jaw>.05f)
        {
            assert(R.Talk.Speaker()==R.C.Lead);
            ++Replies;
        }
        R.Step();
    }
    assert(!R.Talk.Words() && (Replies>0)==Dialog);
    assert((Turn>.15f)==R.C.Caught && (PeakBrow>.2f)==R.C.Caught);
    assert((Pressure>=.31f)==(!Skip && R.C.Place==Stop::Paint));
    std::cout<<(U ? "utug":"hero")<<','<<int(Way)<<','<<Hz<<','<<R.Steps<<','
             <<R.Prior.Brow<<','<<Turn<<','<<PeakBrow<<','<<Pressure<<','<<Rate<<','
             <<Head<<','<<Nod<<','<<Speed<<','<<Deviation<<'\n';
}

void Restart(bool U,int Hz)
{
    DriverRun R(U,Route::Caught,Hz);
    for (int I=0;I<Hz/5;++I) R.Step();
    assert(R.Face().Glance>.12f && R.Face().DriverYaw<1.f);
    for (int I=0;I<Hz/10;++I) R.Step(4.);
    assert(R.Face().Glance==0);
    R.Step();
    assert(R.Face().Glance==0);
    R.C.Lead=R.C.Partner();
    R.Step();
    R.C.Lead=R.C.Partner();
    assert(R.Face()==FaceCue{});
}
}

int main(int argc,char** argv)
try
{
    if (argc==1)
    {
        std::cout<<"actor,route,hz,steps,last_brow,peak_yaw_rad,peak_brow,lip_drop,peak_rate,head_deg,nod_deg,peak_deg_s,delta_vs_30_deg\n";
        for (bool U:{false,true}) for (int Hz:{30,60,120})
        {
            for (auto Way:{Route::Caught,Route::Miss,Route::Tripod,Route::Release,Route::Timeout,
                Route::Skip,Route::Blocked,Route::Rolling,Route::Second,Route::Bypass}) Check(U,Way,Hz);
            Restart(U,Hz);
        }
        return 0;
    }
    if (argc!=8) return 2;
    const bool U=std::string_view(argv[4])=="utug";
    const bool Got=std::string_view(argv[5])=="caught";
    const bool After=std::string_view(argv[6])=="after";
    const int Tick=std::stoi(argv[7]);
    if ((!U && std::string_view(argv[4])!="hero") || (!Got && std::string_view(argv[5])!="miss") ||
        (!After && std::string_view(argv[6])!="before") || Tick<0 || Tick>180) return 2;
    PosadkaGait::Library Gait;
    Load(Gait,fs::path(argv[1])/"runtime/hero.gait");
    Model Rig;
    Load(Rig,fs::path(argv[1+int(U)])/"runtime"/(U ? "utug.rig":"hero.rig"));
    if (PosadkaUtug::IsWitness(Rig)!=U) return 3;
    if (!U && (!PosadkaPortrait::Fit(Rig) || !PosadkaScalp::Fit(Rig))) return 4;
    if (!PosadkaOral::Fit(Rig,U)) return 5;
    DriverRun R(U,Got ? Route::Caught:Route::Miss,120);
    for (int I=0;I<Tick;++I) R.Step();
    const auto Face=After ? R.Reaction.Apply(R.C,R.Line()):R.Line();
    Save(argv[3],Gait,Rig,nullptr,float(R.Steps+Tick)/120.f,R.C,&Face);
    return 0;
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 1;
}
