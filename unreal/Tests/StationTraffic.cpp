// Из unreal/ после RestoreData
// c++ -O2 -std=c++20 Tests/StationTraffic.cpp -o StationTraffic
// ./StationTraffic Content/PosadkaData/runtime/traffic.bin > traffic.csv
// Полный поток с нуля. До QTE игрок следует по оси полосы с регулятором
// дистанции. Затем тормозит на плоской опоре шасси 120 Гц. Рельеф и лучи
// по статике P35M отдельно проверяет StationRoad.py.
#include "../Source/Posadka35/PosadkaStation.h"
#include "../Source/Posadka35/PosadkaNorthLanes.h"
#include "../Source/Posadka35/PosadkaHandoff.h"
#include "PassengerLens.h"
#include <cstdio>
#include <string_view>
#include <fstream>
#include <iterator>
#include <stdexcept>

namespace
{
using namespace PosadkaStory;
using namespace PosadkaTraffic;
constexpr int Torp=PosadkaLineup::Torp;

void Check(bool Ok,const char* What)
{
    if (!Ok) throw std::runtime_error(What);
}

// Консервативно считаем другие машины непрозрачными по всему габариту в плане.
bool Blocks(const Pose& Car,double X,double Y,double DX,double DY)
{
    const auto Box=PosadkaLineup::Layout(Car.Type).Extent;
    const double C=std::cos(Car.Heading),S=std::sin(Car.Heading);
    X-=Car.X;
    Y-=Car.Y;
    double Begin=0.,End=1.;
    const auto Clip=[&](double Origin,double Dir,double Half)
    {
        if (std::abs(Dir)<1.e-10) return std::abs(Origin)<=Half;
        const double A=(-Half-Origin)/Dir,B=(Half-Origin)/Dir;
        Begin=std::max(Begin,std::min(A,B));
        End=std::min(End,std::max(A,B));
        return Begin<=End;
    };
    return Clip(C*X+S*Y,C*DX+S*DY,.01*Box.X) && Clip(C*Y-S*X,C*DY-S*DX,.01*Box.Y);
}

NumberView Observe(const Pose& P,const Flow& F,int Id,PassengerLens::Point Eye)
{
    const auto& T=F.Slots[Id].Car;
    const double C=std::cos(P.Heading),S=std::sin(P.Heading);
    const double U=std::cos(T.Heading),V=std::sin(T.Heading);
    const double X=100.*(P.X-T.X)+C*Eye.X-S*Eye.Y;
    const double Y=100.*(P.Y-T.Y)+S*Eye.X+C*Eye.Y;
    return StationLens::Inspect(X*U+Y*V,Y*U-X*V,Eye.Z,[&](double A,double Z)
    {
        return ((A*U-X)*C+(A*V-Y)*S)/std::hypot(A*U-X,A*V-Y,Z-Eye.Z);
    },[&](double A,double B,double)
    {
        for (const auto& Other:F.Slots)
            if (Other.Active() && &Other.Car!=&T &&
                Blocks(Other.Car,T.X+X*.01,T.Y+Y*.01,(A*U-B*V-X)*.01,(A*V+B*U-Y)*.01)) return true;
        return false;
    });
}

double Approach(const Flow& F,int Path,double S,double V,double Dt,double Limit)
{
    // 11 м между центрами плюс 1,2 с запаса при движении за попутной машиной.
    for (const auto& A:F.Slots) if (A.Path==Path && A.S>S && A.S-S<80.)
    {
        const double Gap=A.S-S-11.,Lead=A.Car.Speed;
        const double Safe=std::sqrt(std::max(0.,Lead*Lead+2.*2.9*Gap));
        Limit=std::min({Limit,Safe,std::max(0.,Lead+.60*(Gap-V*1.20))});
    }
    return V+std::clamp(Limit-V,-3.2*Dt,1.6*Dt);
}

void Run(Flow F,const StationRun& Station,int Lane,int Hz,bool Wet,int Slow,double Kmh,bool Physical,Hero Driver)
{
    const auto L=Station.Lanes[Lane],Other=Station.Lanes[1-Lane];
    const auto& R=F.Roads[L.Path];
    const double Dt=float(1./Hz);
    double Offset=-500.,Z=0.,Gap=500.,Spawn=0.,Frame=0.;
    PosadkaDrive::State Car;
    Car.Spec=PosadkaLineup::Cars[Torp].Spec;
    Car.HalfTrack=.01*PosadkaLineup::Hub(1,Torp).Y;
    Car.RearHalfTrack=.01*PosadkaLineup::Hub(3,Torp).Y;
    Car.SetRoadWetness(Wet ? 1. : 0.,true);
    Car.Vx=35./3.6;
    PosadkaDrive::Contact Wheels[4];
    for (int I=0;I<4;++I)
    {
        const auto H=PosadkaLineup::Hub(I,Torp);
        Wheels[I]={.01*H.X,.01*H.Y,0.,true};
    }
    PassengerLens Lens{Physical};
    Campaign C;
    C.Lead=Driver;
    C.Film=C.Together=true;
    C.Place=Stop::Station;
    int Slot=-1,Signal=-1;
    for (int N=0;N<145*Hz;++N)
    {
        Pose P=R.Sample(L.S+Offset,Torp);
        P.Speed=Car.Vx;
        auto Player=Body(P);
        Player.HalfLength=PosadkaLineup::Layout(Torp).TrafficLength;
        Player.HalfWidth=PosadkaLineup::Layout(Torp).TrafficWidth;
        for (const auto& A:F.Slots) if (A.Active())
        {
            Check(!Touch(A.Car,Player),"player overlaps civilian");
            if (A.Path==L.Path && A.S>L.S+Offset) Gap=std::min(Gap,A.S-L.S-Offset);
        }
        const bool InShot=C.Mode==Phase::Brake;
        Input In;
        In.Metres=std::hypot(P.X-Station.X,P.Y-Station.Y);
        In.SpeedKmh=std::hypot(Car.Vx,Car.Vy,Car.Vz)*3.6;
        In.Handbrake=Signal>=0 && N>=Signal+Hz/5;
        if (Slot>=0)
        {
            Check(Station.Target(F)==Slot,"lost taxi or changed slot");
            const auto& A=F.Slots[Slot];
            Check(A.Path==Other.Path && A.Car.Type==Torp,"wrong taxi");
            In.Plate=Observe(P,F,Slot,Lens.Eye);
        }
        if (C.Advance(Dt,In))
        {
            Check(C.Caught && C.Clue() && C.Place==Stop::Square && In.Plate==NumberView::Front,
                  "missed clear photo");
            Check(In.SpeedKmh<1. && Slot>=0,"photo while still driving");
            const auto& A=F.Slots[Slot];
            // Такси может ещё тормозить у остановки. До успешного снимка
            // оно обязано оставаться в кадре на первом заказе, без подмены.
            Check(A.S<=Other.S+10.01 && A.Dwell>0. && A.Car.Speed<=8.,"missed first taxi");
            const auto Before=A.Car;
            Station.Reserve(F,Player,false,false);
            Check(F.Reserved<0 && A.Taxi() && !A.Dwell && A.Car.X==Before.X && A.Car.Y==Before.Y,
                  "changed or removed car at shutter");
            if (Physical) Lens.Report(C,In.Plate,P,&Before,L.Path,Hz,Wet,"traffic",Slow,Kmh,N*Dt);
            else std::printf("%d,%d,%d,%d,%d,%.1f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n",
                L.Path,Hz,int(Wet),Slow,Slot,Kmh,Gap,Spawn,A.Car.Speed*3.6,Frame,Offset,A.S-Other.S,N*Dt);
            return;
        }
        Lens.Tick(C,Dt,P,Slot>=0 ? &F.Slots[Slot].Car:nullptr);
        if (!InShot && C.Mode==Phase::Brake) Frame=Offset;
        if (Signal<0 && C.Brake.Open()) Signal=N+1;
        Station.Reserve(F,Player,true,N==0);
        if (!N)
        {
            F.Reset(Player);
            for (const auto& A:F.Slots) Check(A.Active(),"initial traffic not full");
        }
        const bool Occupied=F.Reserved>=0 && F.Slots[F.Reserved].Active();
        Station.Dispatch(F,Player,nullptr,{});
        if (Slot<0 && Station.Target(F)>=0)
        {
            Slot=Station.Target(F);
            const auto& T=F.Slots[Slot].Car;
            Spawn=std::hypot(T.X-P.X,T.Y-P.Y);
            Check(!Occupied && Spawn>=150. && Spawn<235.,"invalid dispatch");
            for (const auto& A:F.Slots) if (A.Active() && &A.Car!=&T)
                Check(std::hypot(T.X-A.Car.X,T.Y-A.Car.Y)>=24.,"spawn near civilian");
        }
        F.Advance(Dt,Player,nullptr,Wet);
        if (!InShot)
        {
            Car.Vx=Approach(F,L.Path,L.S+Offset,Car.Vx,Dt,(Offset>=-Slow ? Kmh:35.)/3.6);
            Offset+=Car.Vx*Dt;
            continue;
        }
        PosadkaDrive::Controls Keys;
        Keys.Handbrake=In.Handbrake;
        if (In.Handbrake && In.SpeedKmh>=1.) Keys.Throttle=-1.;
        for (int K=0;K<120/Hz;++K)
        {
            PosadkaDrive::Road Ground(Wheels,Car.Pitch,Car.Roll);
            Car.Support(Ground,Wheels,1.,Z);
            Car.Advance(Keys,Ground,Z);
            Offset+=Car.Vx*PosadkaDrive::StepTime;
        }
    }
    throw std::runtime_error("station timeout");
}
}

int main(int argc,char** argv)
{
    const bool Physical=argc==3 && std::string_view(argv[2])=="--physical";
    if (argc!=2 && !Physical) return 2;
    std::ifstream File(argv[1],std::ios::binary);
    std::vector<std::uint8_t> Bytes((std::istreambuf_iterator<char>(File)),{});
    Flow Map;
    if (!Map.Load(Bytes.data(),Bytes.size()) || !PosadkaNorthLanes::Extend(Map)) return 2;
    StationRun Station;
    Station.Bind(Map,400.1967502572552,396.20748121888406);
    Check(Station.Lanes[0].Path==4 && Station.Lanes[1].Path==5,"station lanes");
    Check(Blocks({0.,0.,0.,0.,0.,0.,Torp},-8.,0.,16.,0.) &&
          !Blocks({0.,0.,0.,0.,0.,0.,Torp},-8.,3.,16.,0.),"civilian sight test");
    if (Physical) PassengerLens::Header();
    else std::puts("lane,hz,wet,slow_at_m,slot,approach_kmh,min_lead_m,spawn_range_m,taxi_kmh,"
              "frame_offset_m,photo_offset_m,taxi_offset_m,elapsed_s");
    for (int Lane:{0,1}) for (int Hz:{30,60,120}) for (bool Wet:{false,true})
    for (int Slow:{80,100,120,150,180}) for (double Kmh:{18.,6.,8.5,9.})
    {
        if (Slow!=180 && Kmh!=18.) continue;
        try
        {
            Run(Map,Station,Lane,Hz,Wet,Slow,Kmh,Physical,Hero::Tsarev);
            if (Physical) Run(Map,Station,Lane,Hz,Wet,Slow,Kmh,true,Hero::Utyug);
        }
        catch (const std::exception& E)
        {
            std::fprintf(stderr,"lane=%d Hz=%d wet=%d slow=%d kmh=%g: %s\n",Lane+4,Hz,int(Wet),Slow,Kmh,E.what());
            return 1;
        }
    }
    std::fprintf(stderr,"StationTraffic: %d photos, dry/wet, 30/60/120 Hz, nine slots on reset\n",Physical ? 192:96);
}
