// c++ -std=c++20 -O2 Tests/StoryRetake.cpp -o Saved/StoryRetake
// Saved/StoryRetake --brake > Saved/StoryRetake.csv
#include "../Source/Posadka35/PosadkaStory.h"
#include "../Source/Posadka35/PosadkaLineup.h"
#include <cstdio>
#include <stdexcept>
#include <string>

namespace
{
using namespace PosadkaStory;
using Bytes=std::array<uint8_t,8>;
#define CHECK(x) do { if (!(x)) throw std::runtime_error("StoryRetake.cpp "+std::to_string(__LINE__)+" " #x); } while(false)

void Reload(Campaign& C)
{
    const auto Saved=C.Encode();
    CHECK(C.Decode(Saved.data(),Saved.size()) && C.Encode()==Saved);
    CHECK(!C.Time && !C.Brake.Time && !C.Brake.Early() && !C.Brake.Progress());
    CHECK(C.Mode==(C.Place==Stop::End ? Phase::Finished:Phase::Travel));
}

void Records()
{
    // Cover every combination with the extension or reserved bit set.
    // Story.cpp already exhausts the old 0..63 flag set.
    Campaign C;
    int Legal=0;
    for (int Flags=64;Flags<=255;++Flags) for (int Place=0;Place<=int(Stop::End);++Place)
    for (int End=0;End<=int(Ending::SecondTake);++End)
    {
        const Bytes Data={'P','3','5',1,uint8_t(Place),uint8_t(Flags),uint8_t(End),
                          uint8_t(73+11*Place+17*Flags+31*End)};
        const bool Allowed=Place==int(Stop::Station) && !End && (Flags&~(1|2|16))==64;
        const auto Old=C.Encode();
        CHECK(C.Decode(Data.data(),Data.size())==Allowed);
        CHECK(C.Encode()==(Allowed ? Data:Old));
        if (!Allowed) continue;
        ++Legal;
        CHECK(C.SecondPass && !C.Caught && C.StationDriver==Hero::Tsarev);
        for (int Bit=0;Bit<64;++Bit)
        {
            auto Bad=Data;
            Bad[Bit/8]^=uint8_t(1u<<(Bit%8));
            CHECK(!C.Decode(Bad.data(),Bad.size()) && C.Encode()==Data);
        }
    }
    CHECK(Legal==8);
    for (int Place=0;Place<=int(Stop::End);++Place)
    for (auto Mode:{Phase::Travel,Phase::Scene,Phase::Choice,Phase::Brake,Phase::Finished})
    {
        Campaign Blocked;
        Blocked.Place=Stop(Place);
        Blocked.Mode=Mode;
        Blocked.Lead=Hero::Utyug;
        if (Blocked.Place==Stop::Paint && Mode==Phase::Travel) continue;
        const auto Before=Blocked.Encode();
        CHECK(!Blocked.Retake() && Blocked.Encode()==Before && Blocked.Mode==Mode);
    }
}

void Boundaries()
{
    Cue Brake;
    for (bool Extra:{false,true,true,false})
    {
        const double Last=Extra ? 2.75:2.15;
        Brake.Reset(Extra);
        CHECK(Brake.Advance(Last,false)==Outcome::Waiting && Brake.Open());
        CHECK(Brake.Advance(.449999,true)==Outcome::Waiting);
        CHECK(Brake.Advance(.000001,true)==Outcome::Success);
        CHECK(std::abs(Brake.Time-(Extra ? 3.2:2.6))<1.e-9);
        Brake.Reset(Extra);
        CHECK(Brake.Advance(Last+.000001,false)==Outcome::Waiting);
        CHECK(Brake.Advance(.45,true)==Outcome::Miss);
    }
}

enum class Attempt { Late,Early,Short,TooLate,Outside,Rolling };

// Pressing at 2.6 s fails at the original station and succeeds on a retake.
// Keep the physical stop and range independent of the handbrake signal.
void Drive(Campaign& C,int Hz,Attempt Action)
{
    const double Dt=float(1./Hz);
    const bool Extra=C.SecondPass;
    const auto Saved=C.Encode();
    Input In;
    In.Plate=NumberView::Front;
    In.Metres=55.;
    for (double Speed:{0.,5.99,30.01})
    {
        In.SpeedKmh=Speed;
        CHECK(!C.Advance(Dt,In) && C.Mode==Phase::Travel);
    }
    In.SpeedKmh=18.;
    CHECK(!C.Advance(Dt,In) && C.Mode==Phase::Brake && !C.Swap(0.,true,true));
    int Writes=0,Signal=-1,Frame=0;
    for (;Frame<7*Hz && C.Mode==Phase::Brake;++Frame)
    {
        if (Signal<0 && C.Brake.Open()) Signal=Frame;
        In.Handbrake=Action==Attempt::Early || Frame>=Hz*(Action==Attempt::TooLate ? 14:13)/5;
        if (Action==Attempt::Short && Frame>=Hz*14/5) In.Handbrake=false;
        if (Frame>=3*Hz && Action!=Attempt::Rolling) In.SpeedKmh=0.;
        if (Action==Attempt::Outside && Frame>=3*Hz) In.Metres=65.01;
        CHECK(C.Encode()==Saved);
        Writes+=C.Advance(Dt,In);
    }
    CHECK(Writes==1 && Signal==Hz*3/5 && C.Mode==Phase::Travel);
    const bool Success=Extra && Action==Attempt::Late;
    CHECK(C.Caught==Success && C.Place==(Success ? Stop::Square:Stop::Paint));
    CHECK(!C.SecondPass && C.StationDriver==C.Lead && !(C.Encode()[5]&64));
    if (!Extra || Action==Attempt::Early || Action==Attempt::TooLate || Action==Attempt::Short)
        CHECK(Frame==Hz*(Extra ? 16:13)/5);
    Reload(C);
}

void Reshoot(Campaign& C)
{
    CHECK(C.Place==Stop::Paint && C.Mode==Phase::Travel && C.Lead==C.StationDriver);
    const auto Photographer=C.Partner();
    const bool Film=C.Film,Together=C.Together;
    const auto Old=C.Encode();
    CHECK(!C.Retake() && C.Encode()==Old);
    CHECK(C.Transfer(0.,true,true,[]{return true;}));
    Reload(C);
    int Writes=0;
    Writes+=C.Retake();
    const auto Saved=C.Encode();
    Writes+=C.Retake();
    CHECK(Writes==1 && C.Encode()==Saved && (Saved[5]&64));
    CHECK(C.Lead==Photographer && C.Film==Film && C.Together==Together);
    CHECK(C.Place==Stop::Station && C.SecondPass && !C.Caught && C.StationDriver==Hero::Tsarev);
    Reload(C);
}

void Cancel(Campaign& C)
{
    const auto Saved=C.Encode();
    Input In;
    In.Plate=NumberView::Front;
    In.SpeedKmh=18.;
    CHECK(!C.Advance(.01,In) && C.Mode==Phase::Brake);
    CHECK(!C.Advance(2.65,In) && C.Brake.Open());
    In.Handbrake=true;
    CHECK(!C.Advance(.1,In) && C.Brake.Progress()>0.);
    auto Copy=C;
    Copy.Interrupt();
    CHECK(Copy.Mode==Phase::Travel && Copy.SecondPass && Copy.Encode()==Saved);
    CHECK(!Copy.Brake.Time && !Copy.Brake.Progress() && !Copy.Time);
    Reload(C);
    CHECK(C.SecondPass && C.Encode()==Saved);
}

Ending Finish(Campaign C,int Pick,double Dt,bool Detour)
{
    Input In;
    In.Press=true;
    if (Detour)
    {
        CHECK(C.Clue());
        In.Metres=1000.;
        CHECK(!C.Advance(Dt,In) && C.Place==Stop::Garage);
        CHECK(C.Advance(Dt,Input{.Skip=true}) && C.Negative);
        Reload(C);
    }
    In.Metres=0.;
    In.GarageMetres=1000.;
    CHECK(!C.Advance(Dt,In) && C.Place==Stop::Square);
    CHECK(!C.Advance(Dt,Input{.Skip=true}) && C.Mode==Phase::Choice);
    CHECK(C.Choices()==2);
    for (int Old:{3,4}) CHECK(!C.Advance(Dt,Input{.Pick=Old}) && C.Mode==Phase::Choice);
    const Ending Expected=C.Resolve(Pick);
    CHECK(C.Advance(Dt,Input{.Pick=Pick}) && C.Place==Stop::End && C.Encode()[3]==2);
    Reload(C);
    CHECK(C.Final==Expected && C.Negative==Detour && !C.SecondPass && C.Live==(Pick==2) && !C.Legacy);
    return C.Final;
}

void Routes(int Hz)
{
    const double Dt=float(1./Hz);
    std::array<int,5> Endings{};
    int Failures=0;
    for (bool Film:{false,true}) for (bool Together:{false,true})
    for (auto Driver:{Hero::Tsarev,Hero::Utyug}) for (bool Swap:{false,true})
    {
        Campaign C;
        for (auto Place:{Stop::Start,Film ? Stop::Projector:Stop::Parts,Stop::Shop})
        {
            CHECK(C.Place==Place);
            if (!C.CanStart()) CHECK(C.Swap(0.,true,true));
            CHECK(!C.Advance(Dt,Input{.Press=true}) && C.Framed());
            const bool Direct=Place==Stop::Projector || Place==Stop::Parts;
            CHECK(C.Advance(Dt,Input{.Skip=true})==Direct);
            if (!Direct) CHECK(C.Advance(Dt,Input{.Pick=(Place==Stop::Start ? Film:Together) ? 1:2}));
        }
        if (C.Lead!=Driver) CHECK(C.Swap(0.,true,true));
        CHECK(!C.SecondPass && C.Film==Film && C.Together==Together);
        Drive(C,Hz,Attempt::Late);
        Reshoot(C);
        if (Swap) CHECK(C.Swap(0.,true,true));
        Cancel(C);
        CHECK(C.Lead==(Swap ? Driver:Campaign::Other(Driver)));
        for (auto Action:{Attempt::Early,Attempt::Short,Attempt::TooLate,Attempt::Outside,Attempt::Rolling})
        {
            auto Miss=C;
            Drive(Miss,Hz,Action);
            Reshoot(Miss);
            Drive(Miss,Hz,Attempt::Late);
            CHECK(Miss.Caught && Miss.Lead==C.Partner());
            ++Failures;
        }
        Drive(C,Hz,Attempt::Late);
        CHECK(C.Caught && C.Clue()==(Film && Together));
        for (int Pick:{1,2})
        {
            ++Endings.at(int(Finish(C,Pick,Dt,false)));
            if (C.Clue()) ++Endings.at(int(Finish(C,Pick,Dt,true)));
        }
        for (auto Decision:{Job::Kept,Job::Broken})
        {
            // Смена водителя и новый заезд не сбрасывают поручения.
            if (Decision==Job::Kept && !(Film && Together)) continue;
            Campaign Saved;
            Saved.Place=Stop::Station;
            Saved.Lead=Driver;
            Saved.Film=Saved.Compared=Film;
            Saved.Together=Together;
            Saved.Mix=Saved.Keys=Decision;
            Reload(Saved);
            Drive(Saved,Hz,Attempt::Late);
            Reshoot(Saved);
            if (Swap) CHECK(Saved.Swap(0.,true,true));
            Drive(Saved,Hz,Attempt::Late);
            CHECK(Saved.Compared==Film && Saved.Mix==Decision && Saved.Keys==Decision);
            for (int Pick:{1,2}) ++Endings.at(int(Finish(Saved,Pick,Dt,Saved.Clue())));
        }
    }
    CHECK(Failures==80 && (Endings==std::array<int,5>{0,68,4,4,4}));
    std::printf("%d Hz completed retries after errors=%d endings=%d/%d/%d/%d\n",
                Hz,Failures,Endings[1],Endings[2],Endings[3],Endings[4]);
}

// Flat road and stock 2114, identical wetness and contact setup to StoryBrake.
// Wait two seconds after the signal, outside the original cue. Read actual
// speed and position before each render frame, stepping the chassis at 120 Hz.
enum class Pedals { Hand, Both, Early };
void BrakeRun(int Hz,int Kmh,bool Wet,Hero Driver,Pedals Action)
{
    const double Dt=float(1./Hz);
    Campaign C;
    C.Place=Stop::Station;
    C.Lead=Campaign::Other(Driver);
    Drive(C,Hz,Attempt::Late);
    Reshoot(C);
    CHECK(C.Lead==Driver);
    constexpr int Id=PosadkaLineup::Torp;
    PosadkaDrive::State Car;
    Car.Spec=PosadkaLineup::Cars[Id].Spec;
    Car.HalfTrack=.01*PosadkaLineup::Hub(1,Id).Y;
    Car.RearHalfTrack=.01*PosadkaLineup::Hub(3,Id).Y;
    Car.SetRoadWetness(Wet ? 1.:0.,true);
    Car.Vx=Kmh/.036*.01;
    PosadkaDrive::Contact Wheels[4];
    for (int I=0;I<4;++I)
    {
        const auto H=PosadkaLineup::Hub(I,Id);
        Wheels[I]={.01*H.X,.01*H.Y,0.,true};
    }
    double X=-55.,Y=0.,Z=0.;
    int Signal=-1,Press=-1;
    for (int Frame=0;Frame<7*Hz;++Frame)
    {
        Input In;
        In.Plate=NumberView::Front;
        In.SpeedKmh=.036*std::hypot(100.*Car.Vx,100.*Car.Vy,100.*Car.Vz);
        In.Metres=std::hypot(X,Y);
        if (Signal<0 && C.Brake.Open()) Signal=Frame;
        if (Press<0 && (Action==Pedals::Early || (Signal>=0 && Frame>=Signal+2*Hz))) Press=Frame;
        In.Handbrake=Press>=0;
        if (C.Advance(Dt,In))
        {
            CHECK(Signal==1+Hz*3/5 && Press>=0 && !C.SecondPass && !Car.Tyres.Mask);
            CHECK(C.Caught==(Action!=Pedals::Early) && C.Place==(C.Caught ? Stop::Square:Stop::Paint));
            if (C.Caught) CHECK(In.SpeedKmh<1. && In.Metres<=65.);
            else CHECK(Frame==Hz*16/5);
            std::printf("%d,%d,%d,%d,%s,%.6f,%.6f,%.6f,%.6f,%.6f,%d\n",
                        Hz,Kmh,int(Wet),int(C.StationDriver),Action==Pedals::Early ? "early":Action==Pedals::Both ? "space_s":"space",
                        double(Signal)/Hz,double(Press)/Hz,double(Frame)/Hz,In.SpeedKmh,In.Metres,int(C.Caught));
            return;
        }
        if (!Frame) CHECK(C.Mode==Phase::Brake);
        PosadkaDrive::Controls Keys;
        Keys.Handbrake=In.Handbrake;
        if (Action==Pedals::Both && In.Handbrake && In.SpeedKmh>=1.) Keys.Throttle=-1.;
        for (int I=0;I<120/Hz;++I)
        {
            PosadkaDrive::Road Ground(Wheels,Car.Pitch,Car.Roll);
            Car.Support(Ground,Wheels,1.,Z);
            Car.Advance(Keys,Ground,Z);
            X+=Car.Vx*PosadkaDrive::StepTime;
            Y+=Car.Vy*PosadkaDrive::StepTime;
            CHECK(std::isfinite(X+Y+Z) && !Car.Tyres.Overturned);
        }
    }
    throw std::runtime_error("no decision");
}
}

int main(int Argc,char** Argv)
try
{
    if (Argc==2 && std::string(Argv[1])=="--brake")
    {
        std::puts("hz,entry_kmh,wet,driver,keys,signal_s,press_s,decision_s,decision_kmh,distance_to_poi_m,caught");
        for (int Hz:{30,60,120}) for (bool Wet:{false,true}) for (int Kmh=6;Kmh<=30;++Kmh)
        for (auto Driver:{Hero::Tsarev,Hero::Utyug}) for (auto Action:{Pedals::Hand,Pedals::Both,Pedals::Early})
            BrakeRun(Hz,Kmh,Wet,Driver,Action);
        return std::fflush(stdout)==0 ? 0:1;
    }
    if (Argc!=1) return 2;
    Records();
    Boundaries();
    for (int Hz:{30,60,120}) Routes(Hz);
    return 0;
}
catch (const std::exception& E)
{
    std::fprintf(stderr,"%s\n",E.what());
    return 1;
}
