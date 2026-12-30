// From unreal/ with runtime/traffic.bin. Positions in UE metres, headings in radians.
#include "../Source/Posadka35/PosadkaStation.h"
#include "../Source/Posadka35/PosadkaNorthLanes.h"
#include "../Source/Posadka35/PosadkaHandoff.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>

namespace
{
using namespace PosadkaStory;
using namespace PosadkaTraffic;
constexpr int Torp=PosadkaLineup::Torp;

NumberView Observe(const Pose& P,const Pose& T,int Block=-1)
{
    const double C=std::cos(P.Heading),S=std::sin(P.Heading);
    const double U=std::cos(T.Heading),V=std::sin(T.Heading);
    const double X=100.*(P.X-T.X)+C*StationLens::EyeX-S*StationLens::EyeY;
    const double Y=100.*(P.Y-T.Y)+S*StationLens::EyeX+C*StationLens::EyeY;
    int Rays=0;
    return StationLens::Inspect(X*U+Y*V,Y*U-X*V,StationLens::EyeZ,[&](double A,double Z)
    {
        return ((A*U-X)*C+(A*V-Y)*S)/std::hypot(A*U-X,A*V-Y,Z-StationLens::EyeZ);
    },[&](double,double,double){return Rays++==Block;});
}

void Row(const char* Tag,const Pose& P,const Pose& T,double Time,NumberView Plate)
{
    std::printf("%s,%.6f,%.6f,%.8f,%.6f,%.6f,%.8f,%.6f,%.5f,%.5f,%d\n",Tag,P.X,P.Y,P.Heading,
                T.X,T.Y,T.Heading,Time,P.Speed*3.6,T.Speed*3.6,int(Plate));
}

enum class Take { Clean,ShortBlock,Lost,Crash,Miss };
void Run(const Flow& Map,const StationRun& Station,int Lane,int Hz,bool Wet,Hero Driver,Take Action,bool Log)
{
    Flow F=Map;
    F.Sites.clear(); // isolate this pair. Populated traffic is tested separately.
    const auto L=Station.Lanes[Lane];
    const auto& R=F.Roads[L.Path];
    const double Dt=float(1./Hz);
    double Offset=-182.,Z=0.;
    PosadkaDrive::State Car;
    Car.Spec=PosadkaLineup::Cars[Torp].Spec;
    Car.HalfTrack=.01*PosadkaLineup::Hub(1,Torp).Y;
    Car.RearHalfTrack=.01*PosadkaLineup::Hub(3,Torp).Y;
    Car.SetRoadWetness(Wet ? 1. : 0.,true);
    Car.Vx=5.;
    PosadkaDrive::Contact Wheels[4];
    for (int I=0;I<4;++I)
    {
        const auto H=PosadkaLineup::Hub(I,Torp);
        Wheels[I]={.01*H.X,.01*H.Y,0.,true};
    }
    Campaign C;
    C.Lead=Driver;
    C.Film=C.Together=true;
    C.Place=Stop::Station;
    const auto Saved=C.Encode();
    int Arm=-1,Signal=-1;
    for (int N=0;N<42*Hz;++N)
    {
        Pose P=R.Sample(L.S+Offset,Torp);
        P.Speed=Car.Vx;
        const auto Player=Body(P);
        const bool InShot=Arm>=0;
        const bool Held=Signal>=0 && N>=Signal+Hz/5 && Action!=Take::Miss;
        const int Slot=Station.Target(F);
        Input In;
        In.Metres=std::hypot(P.X-Station.X,P.Y-Station.Y);
        In.SpeedKmh=std::hypot(Car.Vx,Car.Vy,Car.Vz)*3.6;
        In.Handbrake=Held;
        if (Slot>=0)
        {
            auto& Target=F.Slots[Slot];
            assert(Target.Path==Station.Lanes[1-Lane].Path && !Touch(Target.Car,Player));
            if (Held && Action==Take::Crash) Target.Car.Wreck=true;
            const bool Blocked=Held && (Action==Take::Lost || (Action==Take::ShortBlock && N<Signal+2*Hz));
            if (Station.Target(F)>=0) In.Plate=Observe(P,Target.Car,Blocked ? 4:-1);
        }
        if (C.Advance(Dt,In))
        {
            const bool Expect=Action==Take::Clean || Action==Take::ShortBlock;
            assert(C.Caught==Expect && C.Clue()==Expect && C.StationDriver==Driver);
            assert(C.Place==(Expect ? Stop::Square:Stop::Paint));
            assert(C.LostSight==(Action==Take::Lost || Action==Take::Crash));
            assert(!Expect || (In.Plate==NumberView::Front && In.SpeedKmh<1.));
            if (Action==Take::ShortBlock) assert(N-Signal>2*Hz);
            if (Log) Row("photo",P,F.Slots[Slot].Car,N*Dt,In.Plate);
            return;
        }
        assert(C.Encode()==Saved);
        if (Arm<0 && C.Mode==Phase::Brake) Arm=N;
        if (Signal<0 && C.Brake.Open()) Signal=N+1;
        Station.Reserve(F,Player,true,N==0);
        Station.Dispatch(F,Player,nullptr,{});
        const auto& Taxi=F.Slots[F.Reserved];
        assert(Taxi.Taxi());
        if (!N) assert(std::hypot(Taxi.Car.X-P.X,Taxi.Car.Y-P.Y)>=150.);
        if (Log && (!N || N==Arm || N==Signal || N==Signal+Hz/5 || N%Hz==0))
            Row(!N ? "spawn":N==Arm ? "frame":N==Signal ? "signal":Held ? "brake":"approach",P,Taxi.Car,N*Dt,In.Plate);
        F.Advance(Dt,Player,nullptr,Wet);
        // Hold 18 km/h up to the cue, then feed both brakes into the 120 Hz chassis.
        if (!InShot) { Offset+=Car.Vx*Dt; continue; }
        PosadkaDrive::Controls Keys;
        Keys.Handbrake=Held;
        if (Held && In.SpeedKmh>=1.) Keys.Throttle=-1.;
        for (int K=0;K<120/Hz;++K)
        {
            PosadkaDrive::Road Ground(Wheels,Car.Pitch,Car.Roll);
            Car.Support(Ground,Wheels,1.,Z);
            Car.Advance(Keys,Ground,Z);
            Offset+=Car.Vx*PosadkaDrive::StepTime;
        }
    }
    assert(false && "station run timed out");
}
}

int main(int argc,char** argv)
{
    if (argc!=2) return 2;
    std::ifstream File(argv[1],std::ios::binary);
    std::vector<std::uint8_t> Bytes((std::istreambuf_iterator<char>(File)),{});
    Flow Map;
    assert(Map.Load(Bytes.data(),Bytes.size()) && PosadkaNorthLanes::Extend(Map));
    StationRun Station;
    Station.Bind(Map,400.19675,396.20748);
    assert(Station.Lanes[0].Path==4 && Station.Lanes[1].Path==5);
    std::puts("tag,player_x,player_y,player_yaw,taxi_x,taxi_y,taxi_yaw,seconds,player_kmh,taxi_kmh,plate");
    for (int Lane:{0,1}) for (int Hz:{60,30,120}) for (bool Wet:{false,true})
    for (auto Lead:{Hero::Tsarev,Hero::Utyug})
    for (auto A:{Take::Clean,Take::ShortBlock,Take::Lost,Take::Crash,Take::Miss})
        Run(Map,Station,Lane,Hz,Wet,Lead,A,!Lane && Hz==60 && !Wet && Lead==Hero::Tsarev && A==Take::Clean);
    std::fprintf(stderr,"120 runs on both lanes at 30/60/120 Hz, both drivers, dry/wet OK\n");
}
