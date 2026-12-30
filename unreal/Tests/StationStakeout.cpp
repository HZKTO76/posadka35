// Из unreal/ после RestoreData:
// c++ -std=c++20 -O2 -UNDEBUG Tests/StationStakeout.cpp -o /tmp/stakeout
// /tmp/stakeout Content/PosadkaData/runtime/traffic.bin
#include "../Source/Posadka35/PosadkaStation.h"
#include "../Source/Posadka35/PosadkaNorthLanes.h"
#include "PassengerLens.h"
#include <fstream>
#include <iterator>
#include <limits>

namespace
{
using namespace PosadkaStory;
using namespace PosadkaTraffic;

void Attempts(int Hz)
{
    const double Dt=float(1./Hz);
    Campaign Start;
    Start.Place=Stop::Station;
    Start.SecondPass=true;
    Start.Keys=Job::Kept;
    const auto Save=Start.Encode();
    const Input Open{.Metres=30.,.Plate=NumberView::Rear,.Tripod=true,.TripodHeld=true};
    const auto Refuse=[&](Input In)
    {
        Campaign C=Start;
        assert(!C.Advance(Dt,In) && !C.Tripod && C.Mode==Phase::Travel);
    };
    auto Bad=Open; Bad.Tripod=false; Refuse(Bad);
    Bad=Open; Bad.TripodHeld=false; Refuse(Bad);
    Bad=Open; Bad.Plate=NumberView::Hidden; Refuse(Bad);
    Bad=Open; Bad.Metres=55.01; Refuse(Bad);
    Bad=Open; Bad.SpeedKmh=1.; Refuse(Bad);
    Bad=Open; Bad.Skip=true; Refuse(Bad);

    Campaign C=Start;
    assert(!C.Advance(Dt,Open) && C.Tripod && C.Mode==Phase::Brake && !C.Swap(0.,true,true));
    auto Hold=Open;
    Hold.Tripod=false;
    for (int I=0;I<Hz;++I)
    {
        assert(!C.Advance(Dt,Hold) && !C.Brake.Open());
        if (C.Time<=C.TripodLift) assert(C.Focus==0.);
    }
    assert(std::abs(C.Focus-.54)<1.e-6 && C.Encode()==Save);
    Campaign Loaded;
    assert(Loaded.Decode(Save.data(),Save.size()) && Loaded.SecondPass && !Loaded.Tripod);
    assert(!Loaded.Advance(Dt,Hold) && Loaded.Mode==Phase::Travel && Loaded.Focus==0.);
    const auto Cancel=[&](Input In)
    {
        auto Attempt=C;
        assert(!Attempt.Advance(Dt,In) && Attempt.Mode==Phase::Travel && !Attempt.Tripod);
        assert(!Attempt.Focus && !Attempt.Caught && Attempt.Encode()==Save);
        assert(!Attempt.Advance(Dt,Open) && Attempt.Tripod);
    };
    Bad=Hold; Bad.TripodHeld=false; Cancel(Bad);
    Bad=Hold; Bad.Skip=true; Cancel(Bad);
    Bad=Hold; Bad.SpeedKmh=1.; Cancel(Bad);
    Bad=Hold; Bad.Metres=55.01; Cancel(Bad);
    Bad=Hold; Bad.SpeedKmh=std::numeric_limits<double>::quiet_NaN(); Cancel(Bad);
    auto Blocked=C;
    Bad=Hold;
    Bad.Plate=NumberView::Hidden;
    for (int i=0;i<7*Hz;++i) assert(!Blocked.Advance(Dt,Bad));
    assert(Blocked.Mode==Phase::Travel && !Blocked.Tripod && !Blocked.TripodArmed);
    assert(!Blocked.Advance(Dt,Hold) && Blocked.Mode==Phase::Travel && Blocked.Encode()==Save);
    auto Paused=C;
    Paused.Interrupt();
    assert(!Paused.Tripod && !Paused.Focus && Paused.Encode()==Save);
    assert(!C.Advance(5.,Hold) && C.Focus<.65);
    for (auto View:{NumberView::Hidden,NumberView::Front})
    {
        Bad=Hold; Bad.Plate=View;
        assert(!C.Advance(Dt,Bad) && C.Tripod && !C.Focus);
        for (int I=0;I<Hz/2;++I) assert(!C.Advance(Dt,Hold));
    }
    for (int I=1;I<Hz/5;++I) assert(!C.Advance(Dt,Hold));
    assert(C.Advance(Dt,Hold) && C.Caught && !C.SecondPass && !C.Tripod);
    assert(C.Place==Stop::Square && !C.Advance(Dt,Hold));
    // Оба способа съёмки должны записать один и тот же исход.
    Input Moving{.Metres=30.,.SpeedKmh=18.,.Plate=Open.Plate};
    assert(!Start.Advance(Dt,Moving) && !Start.Tripod && Start.Mode==Phase::Brake);
    for (int I=0;I<Hz && !Start.Brake.Open();++I) assert(!Start.Advance(Dt,Moving));
    Moving.SpeedKmh=0.;
    Moving.Handbrake=true;
    for (int I=0;I<Hz && !Start.Caught;++I) Start.Advance(Dt,Moving);
    assert(Start.Caught && Start.Encode()==C.Encode());
}

// Реальные полосы и рейс такси, плоская дорога без других машин и статики UE.
void Stationary(Flow F,const StationRun& Run,int Lane,int Hz,bool Wet,Hero Driver)
{
    const double Dt=float(1./Hz);
    const auto L=Run.Lanes[Lane];
    auto P=F.Roads[L.Path].Sample(L.S-30.,PosadkaLineup::Torp);
    P.Speed=0.;
    const auto Player=Body(P);
    F.Sites.clear();
    Run.Reserve(F,Player,true,true);
    Run.Dispatch(F,Player,nullptr,{});
    const int Slot=Run.Target(F);
    assert(Slot>=0 && F.Slots[Slot].Path==Run.Lanes[1-Lane].Path);
    auto& Taxi=F.Slots[Slot].Car;
    Campaign C;
    C.Place=Stop::Station;
    C.Film=C.Together=true;
    C.Lead=Driver;
    PassengerLens Lens{true};
    int First=-1;
    for (int I=0;I<45*Hz;++I)
    {
        assert(Run.Target(F)==Slot && !Touch(Taxi,Player));
        Input In;
        In.Metres=std::hypot(P.X-Run.X,P.Y-Run.Y);
        if (Taxi.Speed<.01 && (!C.Tripod || Lens.Take.Ready()))
        {
            const auto Eye=Lens.Eye;
            const double X=100.*(P.X-Taxi.X)+std::cos(P.Heading)*Eye.X-std::sin(P.Heading)*Eye.Y;
            const double Y=100.*(P.Y-Taxi.Y)+std::sin(P.Heading)*Eye.X+std::cos(P.Heading)*Eye.Y;
            const double U=std::cos(Taxi.Heading),V=std::sin(Taxi.Heading);
            In.Plate=StationLens::Inspect(X*U+Y*V,Y*U-X*V,Eye.Z,[&](double A,double Z)
            {
                return ((A*U-X)*std::cos(P.Heading)+(A*V-Y)*std::sin(P.Heading))/
                    std::hypot(A*U-X,A*V-Y,Z-Eye.Z);
            },[](double,double,double){return false;});
        }
        In.Tripod=First<0 && In.Plate==NumberView::Front;
        if (In.Tripod) First=I;
        In.TripodHeld=First>=0;
        if (C.Advance(Dt,In))
        {
            assert(C.Caught && C.Clue() && !C.Tripod && In.Plate==NumberView::Front);
            const double Held=(I-First)*Dt;
            assert(Held>=1.16-1.e-6 && Held<1.16+Dt+1.e-6);
            Lens.Report(C,In.Plate,P,&Taxi,L.Path,Hz,Wet,"stakeout",30,0.,Held);
            return;
        }
        Lens.Tick(C,Dt,P,&Taxi);
        F.Advance(Dt,Player,nullptr,Wet);
    }
    assert(false && "stationary photo timeout");
}
}

int main(int argc,char** argv)
{
    if (argc!=2) return 2;
    std::ifstream File(argv[1],std::ios::binary);
    std::vector<std::uint8_t> Bytes((std::istreambuf_iterator<char>(File)),{});
    Flow Map;
    if (!Map.Load(Bytes.data(),Bytes.size()) || !PosadkaNorthLanes::Extend(Map)) return 2;
    StationRun Run;
    Run.Bind(Map,400.1967502572552,396.20748121888406);
    assert(Run.Lanes[0].Path==4 && Run.Lanes[1].Path==5);
    PassengerLens::Header();
    for (int Hz:{30,60,120})
    {
        Attempts(Hz);
        for (int Lane:{0,1}) for (bool Wet:{false,true}) for (auto Driver:{Hero::Tsarev,Hero::Utyug})
            Stationary(Map,Run,Lane,Hz,Wet,Driver);
    }
}
