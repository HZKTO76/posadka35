// From unreal/: c++ -std=c++20 -O2 Tests/StoryProof.cpp -o Saved/StoryProof
// Saved/StoryProof --csv > Saved/StoryProof.csv
#include "../Source/Posadka35/PosadkaProof.h"
#include "../Source/Posadka35/PosadkaLineup.h"
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>

namespace
{
using namespace PosadkaStory;
using I=Instruction;
constexpr double Bad=std::numeric_limits<double>::quiet_NaN();
#define CHECK(x) do { if (!(x)) throw std::runtime_error("StoryProof.cpp "+std::to_string(__LINE__)+" " #x); } while(false)

// Test geometry in the local frame of a stationary, level VAZ-2114.
// Same horizontal test as PosadkaWalk::WithinReach, without the UE sweep.
bool NearCar(Mark M)
{
    constexpr auto Box=PosadkaLineup::Layout(PosadkaLineup::Torp).Parked;
    const double X=std::max(0.,std::abs(M.X)-Box.X);
    const double Y=std::max(0.,std::abs(M.Y)-Box.Y);
    return std::abs(M.Z-89.)<60. && std::hypot(X,Y)<=130.;
}

void Lamps(int Side)
{
    constexpr auto Box=PosadkaLineup::Layout(PosadkaLineup::Torp).Parked;
    for (double X:{-306.,-249.}) for (double Y:{65.,118.}) for (double Z:{49.,129.})
    {
        const Mark M{X,Side*Y,Z};
        CHECK(M.Lamp()==Side && NearCar(M) && -M.X-Box.X>=33.);
    }
    for (Mark M: {Mark{-306.01,80,89},{-248.99,80,89},{-270,64.99,89},{-270,118.01,89},
                  {-270,80,48.99},{-270,80,129.01},{Bad,80,89},{-270,Bad,89},{-270,80,Bad}})
    {
        M.Y*=Side;
        CHECK(!M.Lamp());
    }
}

struct Run
{
    int Hz,Side;
    Hero Driver;
    double Dt;
    Campaign C;
    Proof P;
    Sighting S;
    int Frame=0;
    bool Csv=false;

    Run(int Rate,int Lamp,Hero Who,bool Log):Hz(Rate),Side(Lamp),Driver(Who),Dt(float(1./Rate)),Csv(Log)
    {
        // Miss a real brake cue so Campaign records the actual driver.
        C.Place=Stop::Station;
        C.Lead=Driver;
        C.Film=C.Together=true;
        Input Approach{.Metres=50.,.SpeedKmh=19.,.Plate=NumberView::Front};
        CHECK(!C.Advance(Dt,Approach) && C.Mode==Phase::Brake);
        for (int N=1;N<=13*Hz/5;++N) CHECK(C.Advance(Dt,Approach)==(N==13*Hz/5));
        CHECK(C.Place==Stop::Paint && C.Mode==Phase::Travel && C.StationDriver==Driver);
        S.Driver={-275.,91.*Side,89.};
        S.Camera={Proof::PlateX-400.,0.,89.};
        S.Clear=S.Still=S.FirstPerson=true;
        S.Aim=1.;
        CHECK(NearCar(S.Driver) && !NearCar(S.Camera));
    }

    void Tick(I Expected,bool Down,const char* Event=nullptr)
    {
        const auto Old=C.Encode();
        S.Down=Down;
        const bool Write=P.Tick(C,S,Dt);
        ++Frame;
        CHECK(P.Next()==Expected && Write==(Old!=C.Encode()));
        CHECK(!Write || (Expected==I::Print && C.SecondPass));
        CHECK(P.Progress()>=0. && P.Progress()<=1. && std::isfinite(P.Distance()));
        CHECK(P.Finder()==(Expected==I::Aim || Expected==I::Blocked || Expected==I::Expose ||
                           (Expected==I::Release && P.Marked())));
        if (Csv && Event)
        {
            const auto Name=[](Hero H){return H==Hero::Utyug ? "utug":"tsarev";};
            std::printf("%d,%s,%d,%d,%.3f,%s,%s,%s,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.3f,%.9f,%d,%d,%d,%d,%d,%.6f,%d,%d\n",
                Hz,Name(Driver),Side,Frame,1000.*Frame/Hz,Name(C.Lead),C.Place==Stop::Paint ? "paint":"station",Event,
                S.Driver.X,S.Driver.Y,S.Driver.Z,S.Camera.X,S.Camera.Y,S.Camera.Z,P.Distance(),S.Aim,
                S.Clear,S.Still,S.FirstPerson,S.Down,P.Marked(),P.Progress(),C.SecondPass,Write);
        }
        CHECK(Write==(Expected==I::Print && P.SincePrint()==0.));
    }

    void Swap()
    {
        const auto Next=C.Partner();
        CHECK(C.Transfer(0.,true,true,[]{return true;}) && C.Lead==Next);
        CHECK(C.StationDriver==Driver);
    }

    void Setup()
    {
        Swap();
        Tick(I::FindDriver,true,"wrong_role");
        Swap();
        S.Driver.X=-230.;
        Tick(I::StandByLamp,true,"outside_lamp");
        S.Driver.X=-275.;
        S.Still=false;
        Tick(I::Wait,true,"walking");
        S.Still=true;
        Tick(I::Release,true,"early_e");
        CHECK(!P.Marked());
        Tick(I::SetMark,false,"ready");
        Tick(I::Change,true,"marked");
        CHECK(P.Marked());
        const auto Saved=C.Encode();
        int Attempts=0;
        const auto Decline=[&](){++Attempts; return false;};
        CHECK(!C.Transfer(1.,true,true,Decline) && !C.Transfer(0.,false,true,Decline));
        CHECK(!C.Transfer(0.,true,false,Decline) && Attempts==0);
        CHECK(!C.Transfer(.1,true,true,Decline) && Attempts==1 && C.Encode()==Saved);
        Tick(I::Change,true,"swap_refused");
        Swap();
        S.Still=false; // Tab frame
        Tick(I::Wait,true,"tab");
        S.Still=true;
        for (int N=0;N<Hz;++N) Tick(I::Release,true,N==Hz-1 ? "held_across_tab":nullptr);
        CHECK(P.Marked() && P.Progress()==0.);
        Tick(I::Expose,false,"finder_open");
        CHECK(P.Distance()==4.);
    }
};

void Bounds(const Run& Base)
{
    // Each invalid condition interrupts an exposure. Returning to the correct
    // pose must not let a held key start a second exposure.
    const auto Probe=[&](Sighting Input,I Expected)
    {
        Run R=Base;
        R.Csv=false;
        R.Tick(I::Expose,true);
        CHECK(R.P.Progress()>0.);
        R.S=Input;
        R.Tick(Expected,true);
        CHECK(R.P.Marked());
        if (Expected==I::Expose) CHECK(R.P.Progress()>R.Dt/.7);
        else
        {
            CHECK(R.P.Progress()==0.);
            R.S=Base.S;
            R.Tick(I::Release,true);
            R.Tick(I::Expose,false);
            R.Tick(I::Expose,true);
            CHECK(R.P.Progress()>0.);
        }
    };
    for (double Distance:{250.,600.})
    {
        auto S=Base.S;
        S.Camera={Proof::PlateX-Distance,Base.Side*.34*Distance,89.+Base.Side*55.};
        S.Aim=.999390827;
        Probe(S,I::Expose);
        S.Camera.Z+=Base.Side*.01;
        Probe(S,I::MoveAcross);
        S.Camera.Z=89.;
        S.Camera.Y+=Base.Side*.01;
        Probe(S,I::MoveAcross);
    }
    auto S=Base.S;
    S.Camera.X=Proof::PlateX-249.99;
    Probe(S,I::MoveBack);
    S.Camera.X=Proof::PlateX-600.01;
    Probe(S,I::MoveIn);
    S=Base.S;
    S.Camera.X=Bad;
    Probe(S,I::MoveBack);
    S.Camera.X=-std::numeric_limits<double>::infinity();
    Probe(S,I::MoveBack);
    S=Base.S;
    S.Camera.Z=Bad;
    Probe(S,I::MoveAcross);
    S=Base.S;
    S.FirstPerson=false;
    Probe(S,I::UseEyes);
    S=Base.S;
    S.Still=false;
    Probe(S,I::Wait);
    S=Base.S;
    S.Clear=false;
    Probe(S,I::Blocked);
    // A UE visibility ray may miss the driver's capsule. The plate can
    // still be obscured despite an otherwise valid aim on both sides.
    S=Base.S;
    S.Driver={-306.,65.*Base.Side,89.};
    S.Camera={-600.,138.*Base.Side,89.};
    Probe(S,I::Blocked);
    S.Camera.Y*=-1.;
    Probe(S,I::Expose);
    S=Base.S;
    for (double Dot:{.999390826,1.000002,-1.,Bad})
    {
        S.Aim=Dot;
        Probe(S,I::Aim);
    }
}

void Interruptions(const Run& Base)
{
    Run Start=Base;
    Start.Csv=false;
    for (int N=0;N<Start.Hz/2;++N) Start.Tick(I::Expose,true);
    CHECK(Start.P.Progress()>.7);
    const auto Saved=Start.C.Encode();
    for (int Cause=0;Cause<4;++Cause)
    {
        Run R=Start;
        if (Cause==0) R.S.Driver.X=-240.;
        if (Cause==1) R.S.Driver.Y*=-1.;
        if (Cause==2) R.S.Following=true;
        if (Cause==3) R.P.Cancel(true); // map, chase, boarding or reset
        R.Tick(I::FindDriver,true);
        CHECK(!R.P.Marked() && R.P.Progress()==0. && Saved==R.C.Encode());
        R.S=Base.S;
        R.Swap();
        R.Tick(I::Release,true);
        R.Tick(I::SetMark,false);
        R.Tick(I::Change,true);
        R.Swap();
        R.Tick(I::Expose,false);
        CHECK(R.P.Marked());
    }
    for (double Dt:{0.,-1.,Bad,std::numeric_limits<double>::infinity()})
    {
        Run R=Start;
        CHECK(!R.P.Tick(R.C,R.S,Dt) && !R.P.Marked() && R.P.Next()==I::None);
        CHECK(!R.P.Progress() && Saved==R.C.Encode());
    }
    Run R=Start;
    R.Swap();
    R.Tick(I::Change,true);
    R.Swap();
    R.Tick(I::Release,true);
    CHECK(!R.P.Progress());
    R.C.Mode=Phase::Scene;
    R.Tick(I::None,true);
    CHECK(!R.P.Marked());
    R.C.Interrupt();
    CHECK(R.C.Encode()==Saved);
    Campaign Loaded;
    CHECK(Loaded.Decode(Saved.data(),Saved.size()) && Loaded.Encode()==Saved);
    Proof New;
    CHECK(!New.Tick(Loaded,R.S,R.Dt) && New.Next()==I::FindDriver && !New.Marked());
    // A hitch cannot advance the shutter by more than 100 ms.
    Run Hitch=Base;
    Hitch.Csv=false;
    Hitch.Dt=2.;
    Hitch.Tick(I::Expose,true);
    CHECK(std::abs(Hitch.P.Progress()-1./7.)<1.e-6);
}

void Reshoot(Run& R)
{
    const int Frames=7*R.Hz/10;
    for (int N=1;N<Frames;++N) R.Tick(I::Expose,true,N==Frames-1 ? "short":nullptr);
    R.Tick(I::Expose,false,"released");
    CHECK(!R.P.Progress());
    R.Tick(I::Expose,true,"begin");
    R.S.Clear=false;
    R.Tick(I::Blocked,true,"occluded");
    R.S.Clear=true;
    R.Tick(I::Release,true,"unblocked");
    R.Tick(I::Expose,false,"retry");
    for (int N=1;N<Frames;++N)
    {
        R.Tick(I::Expose,true,(N%(R.Hz/10)==0 || N==Frames-1) ? "holding":nullptr);
        CHECK(std::abs(R.P.Progress()-double(N)/Frames)<1.e-6);
    }
    R.Tick(I::Print,true,"print");
    CHECK(R.C.Lead!=R.Driver && R.C.Mode==Phase::Travel && R.C.Place==Stop::Station);
    CHECK(R.C.Film && R.C.Together && R.C.SecondPass && !R.C.Caught && !R.P.Marked());
    CHECK(!R.P.Progress() && R.P.SincePrint()==0.);
    const auto Saved=R.C.Encode();
    auto Exact=R;
    Exact.Csv=false;
    Exact.Dt=1./R.Hz;
    for (int N=1;N<7*R.Hz;++N)
    {
        R.Tick(I::Print,true);
        Exact.Tick(I::Print,true);
    }
    Exact.Tick(I::None,true);
    R.Tick(I::None,true,"hidden");
    CHECK(R.P.SincePrint()==0. && Saved==R.C.Encode());
    Campaign Reload;
    CHECK(Reload.Decode(Saved.data(),Saved.size()) && Reload.Lead==R.C.Lead);
    // Walk back into boarding range opposite the stationary driver.
    R.S.Camera={14.,-155.*R.Side,89.};
    CHECK(NearCar(R.S.Driver) && NearCar(R.S.Camera));
    R.P.Cancel();
    Input In{.Metres=50.,.SpeedKmh=19.,.Plate=NumberView::Front};
    CHECK(!Reload.Advance(R.Dt,In) && Reload.Mode==Phase::Brake);
    for (int N=0;N<8*R.Hz/3;++N) CHECK(!Reload.Advance(R.Dt,In));
    CHECK(Reload.Brake.Open()); // original 2.6 s deadline has already passed
    In.Handbrake=true;
    In.SpeedKmh=0.;
    const int Hold=(45*R.Hz+99)/100;
    for (int N=1;N<=Hold;++N) CHECK(Reload.Advance(R.Dt,In)==(N==Hold));
    CHECK(Reload.Caught && Reload.Clue() && Reload.Place==Stop::Square);
    CHECK(!Reload.SecondPass && Reload.StationDriver==Reload.Lead);
}
}

int main(int argc,char** argv)
try
{
    const bool Csv=argc==2 && std::string_view(argv[1])=="--csv";
    if (!Csv && argc!=1) return 2;
    if (Csv) std::puts("hz,driver,lamp_side,frame,time_ms,active,place,event,driver_x_cm,driver_y_cm,driver_z_cm,"
                       "camera_x_cm,camera_y_cm,camera_z_cm,distance_m,aim_cos,clear,still,first_person,e,marked,"
                       "exposure,second_pass,checkpoint");
    for (int Side:{-1,1}) Lamps(Side);
    for (int Hz:{30,60,120})
    {
        int Routes=0;
        for (Hero Driver:{Hero::Tsarev,Hero::Utyug}) for (int Side:{-1,1})
        {
            Run R(Hz,Side,Driver,Csv);
            R.Setup();
            Bounds(R);
            Interruptions(R);
            Reshoot(R);
            ++Routes;
        }
        if (!Csv) std::printf("%d Hz: %d routes, %d frames to expose, early E, interruptions, reload and station retry OK\n",
                             Hz,Routes,7*Hz/10);
    }
    return std::fflush(stdout)==0 ? 0:1;
}
catch (const std::exception& E)
{
    std::fprintf(stderr,"%s\n",E.what());
    return 1;
}
