// Одинаковый автомобиль для дороги и измерений. Ровная сухая дорога, без впрыска закиси.
#pragma once
#include "PosadkaPerformance.h"
#include "PosadkaDynamics.h"

namespace PosadkaPerf
{
inline void Configure(PosadkaDrive::State& Car,const PosadkaStyle::Catalog& C,const Build& Equipment)
{
    Car.Equipment=Equipment;
    const auto Fitted=[&](const char* Key)
    {
        const auto It=C.Installed.find(Key);
        return It!=C.Installed.end() && It->second>0;
    };
    Car.Wing=Fitted("spoiler") ? .25 : 0.;
    Car.Canards=(Fitted("fcanard") ? .06 : 0.)+(Fitted("rcanard") ? .05 : 0.)+
                (Fitted("splitter") ? .05 : 0.)+(Fitted("diffuser") ? .05 : 0.);
    Car.CamberFront=C.Ride.Camber(false);
    Car.CamberRear=C.Ride.Camber(true);
    Car.TrackFront=C.Ride.Track(false);
    Car.TrackRear=C.Ride.Track(true);
}

inline Stats Measure(const PosadkaStyle::Catalog& C,const Build& Equipment,double Drop)
{
    using namespace PosadkaDrive;
    State Car;
    Configure(Car,C,Equipment);
    Car.Lowering=std::clamp(Drop*.01,0.,.12);
    const Contact Wheels[]={{1.275,-.7,0,true},{1.275,.7,0,true},{-1.155,-.7,0,true},{-1.155,.7,0,true}};
    const Road Flat(Wheels,0,0);
    double Z=0;
    Stats S;
    S.Horsepower=92.*Equipment.Power();
    for (int I=1;I<=120*60;++I)
    {
        Car.Advance({1.,0.,false},Flat,Z);
        if (S.Sprint==0 && Car.Vx*3.6>=100.) S.Sprint=I*StepTime;
        S.Top=std::max(S.Top,Car.Vx*3.6);
    }
    Car.Vx=100./3.6;
    Car.Gear=4;
    Car.Slip=Car.Pedal=Car.Shift=0;
    for (int I=0; I<120*15 && Car.Vx>.01; ++I)
    {
        const double Prior=Car.Vx;
        Car.Advance({-1.,0.,false},Flat,Z);
        S.Braking+=.5*(Prior+std::max(0.,Car.Vx))*StepTime;
    }
    return S;
}

// Пересчитываем длинный прогон только при изменении конфигурации, вне DrawHUD.
struct Stand
{
    Stats Before,After;
    Build Tested;
    double Drop=0;

    void Load(const PosadkaStyle::Catalog& C,double Lowering)
    {
        Drop=Lowering;
        Tested=C.Performance;
        Before=After=Measure(C,Tested,Drop);
    }
    void Refresh(const PosadkaStyle::Catalog& C,const Build& Options)
    {
        if (Tested==Options) return;
        Tested=Options;
        After=Options==C.Performance ? Before : Measure(C,Options,Drop);
    }
};
}
