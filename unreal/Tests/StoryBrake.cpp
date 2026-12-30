// Из unreal/ — c++ -std=c++20 -O2 -Wall -Wextra -Werror -Wshadow -pedantic Tests/StoryBrake.cpp -o /tmp/StoryBrake
// /tmp/StoryBrake > StoryBrake.csv
// Ровная дорога, серийная ВАЗ-2114. Вход в зону с отпущенным газом.
// Один и тот же пробел передаётся контроллеру эпизода и реальному шасси.
#include "../Source/Posadka35/PosadkaLineup.h"
#include "../Source/Posadka35/PosadkaStory.h"
#include <cmath>
#include <cstdio>
#include <stdexcept>

namespace
{
using namespace PosadkaStory;
enum class Action { Hand, Both, Early };

void Check(bool Value,const char* What)
{
    if (!Value) throw std::runtime_error(What);
}

Campaign Station(double Dt)
{
    Campaign C;
    Input Start;
    Start.Press=true;
    Start.GarageMetres=1000.;
    Input Skip;
    Skip.Skip=true;
    Input Pick;
    Pick.Pick=1;
    for (auto Place:{Stop::Start,Stop::Projector,Stop::Shop})
    {
        Check(C.Place==Place && !C.Advance(Dt,Start) && C.Framed(),"scene start");
        const bool Direct=Place==Stop::Projector;
        Check(C.Advance(Dt,Skip)==Direct,"scene skip");
        if (!Direct) Check(C.Advance(Dt,Pick),"scene choice");
    }
    Check(C.Place==Stop::Station && C.Mode==Phase::Travel && C.Film && C.Together,"station");
    return C;
}

void Pass(int Hz,int Kmh,bool Wet,Action Act)
{
    constexpr int Id=PosadkaLineup::Torp;
    const double Dt=float(1./Hz);
    auto C=Station(Dt);
    PosadkaDrive::State Car;
    Car.Spec=PosadkaLineup::Cars[Id].Spec;
    Car.HalfTrack=.01*PosadkaLineup::Hub(1,Id).Y;
    Car.RearHalfTrack=.01*PosadkaLineup::Hub(3,Id).Y;
    Car.SetRoadWetness(Wet ? 1. : 0.,true);
    Car.Vx=Kmh/.036*.01;
    PosadkaDrive::Contact Corners[4];
    for (int K=0;K<4;++K)
    {
        const auto H=PosadkaLineup::Hub(K,Id);
        Corners[K]={.01*H.X,.01*H.Y,0.,true};
    }
    double X=-55.,Y=0.,Z=0.;
    int Signal=-1,Pressed=-1,Decision=-1,Stopped=-1;
    double BrakeX=0.,FinalSpeed=-1.,Range=-1.;
    bool Early=false;
    for (int Frame=0;Frame<7*Hz;++Frame)
    {
        // Скорость берётся до интегрирования очередного кадра, как в TickStory.
        Input In;
        In.Plate=NumberView::Front;
        In.SpeedKmh=std::hypot(Car.Vx*100.,Car.Vy*100.,Car.Vz*100.)*.036;
        In.Metres=std::hypot(X,Y);
        if (C.Brake.Open() && Signal<0) Signal=Frame;
        // Время реакции 200 мс. Контрольный проезд держит пробел с самого входа.
        if (Pressed<0 && (Act==Action::Early || (Signal>=0 && Frame>=Signal+Hz/5)))
        {
            Pressed=Frame;
            BrakeX=X;
        }
        In.Handbrake=Pressed>=0;
        if (C.Advance(Dt,In))
        {
            Check(Decision<0 && (C.Place==Stop::Square || C.Place==Stop::Paint),"unexpected checkpoint");
            Decision=Frame;
            Range=In.Metres;
            FinalSpeed=In.SpeedKmh;
        }
        if (!Frame) Check(C.Mode==Phase::Brake,"entry speed or distance rejected");
        Early|=C.Brake.Early();
        if (Stopped<0 && In.SpeedKmh==0.) Stopped=Frame;
        if (Decision>=0 && Stopped>=0) break;

        PosadkaDrive::Controls Keys;
        Keys.Handbrake=In.Handbrake;
        // S до остановки. Дальше оставляем ручник, не включаем задний ход.
        if (Act==Action::Both && Keys.Handbrake && In.SpeedKmh>=1.) Keys.Throttle=-1.;
        for (int Step=0;Step<120/Hz;++Step)
        {
            PosadkaDrive::Road Ground(Corners,Car.Pitch,Car.Roll);
            Car.Support(Ground,Corners,1.,Z);
            Car.Advance(Keys,Ground,Z);
            X+=Car.Vx*PosadkaDrive::StepTime;
            Y+=Car.Vy*PosadkaDrive::StepTime;
            Check(std::isfinite(X+Y+Z) && Car.Vx>=0. && !Car.Tyres.Overturned,"invalid motion");
        }
    }
    Check(Decision>=0 && Stopped>=Pressed && Signal>=0 && Pressed>=0,"unfinished braking");
    Check(Early==(Act==Action::Early) && !Car.Tyres.Mask,"cue or tyre state");
    Check(C.Caught==(C.Place==Stop::Square) && C.Clue()==C.Caught,"story outcome");
    Check(!C.Caught || (FinalSpeed<1. && Range<=65.),"accepted without a stop");
    const char* Name=Act==Action::Early ? "early" : Act==Action::Both ? "space_s" : "space";
    std::printf("%d,%d,%d,%s,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%d\n",
        Hz,Kmh,int(Wet),Name,double(Signal)/Hz,double(Pressed)/Hz,double(Decision)/Hz,
        FinalSpeed,Range,double(Stopped-Pressed)/Hz,X-BrakeX,int(C.Caught));
    Check(C.Caught==(Act!=Action::Early),Act==Action::Early ? "early hold accepted" : "stop missed");
    Check(Stopped>Pressed && X>BrakeX,"zero braking distance");
    if (Act==Action::Early) Check(Decision==Hz*13/5,"unexpected cue timeout");
}
}

int main()
try
{
    std::puts("hz,entry_kmh,wet,keys,signal_s,press_s,decision_s,decision_kmh,distance_to_poi_m,brake_s,brake_m,caught");
    for (int Hz:{30,60,120}) for (bool Wet:{false,true})
    {
        for (int Kmh=6;Kmh<=30;++Kmh)
            for (auto Keys:{Action::Hand,Action::Both,Action::Early}) Pass(Hz,Kmh,Wet,Keys);
        std::fprintf(stderr,"%d Hz wet=%d 6..30 km/h, 50 stops accepted, 25 early holds rejected\n",Hz,int(Wet));
    }
    return std::fflush(stdout)==0 ? 0 : 1;
}
catch (const std::exception& Error)
{
    std::fprintf(stderr,"StoryBrake: %s\n",Error.what());
    return 1;
}
