// Автономные проверки модели времени. --json blue 1 выдаёт кадр для preview.py.
#include "../Source/Posadka35/PosadkaWeather.h"
#include <cassert>
#include <iomanip>
#include <iostream>
#include <string_view>
using namespace PosadkaWeather;

int main(int Count,char** Args)
{
    Climate C;
    if (Count==4 && std::string_view(Args[1])=="--json")
    {
        constexpr std::array<std::string_view,5> Names{"day","sunset","blue","night","dawn"};
        const auto It=std::find(Names.begin(),Names.end(),Args[2]);
        if (It==Names.end()) return 2;
        C.Reset(Phase(It-Names.begin()),std::string_view(Args[3])=="1");
        const auto S=C.Read();
        std::cout<<std::setprecision(10)<<std::boolalpha
            <<"{\"hour\":"<<S.Hour<<",\"elevation\":"<<S.Elevation<<",\"azimuth\":"<<S.Azimuth
            <<",\"sunLux\":"<<S.SunLux<<",\"sunColor\":["<<S.SunColor[0]<<","<<S.SunColor[1]<<","<<S.SunColor[2]
            <<"],\"sky\":"<<S.Sky<<",\"moonLux\":"<<S.MoonLux<<",\"fog\":"<<S.Fog
            <<",\"wet\":"<<S.Wet<<",\"lamps\":"<<S.Lamps<<",\"headlights\":"<<S.Headlights<<"}\n";
        return 0;
    }
    assert(Count==1);
    for (int I=0;I<1440;++I)
    {
        const auto S=Sample(I/60.,-1.), N=Sample(24.+I/60.,1.1);
        assert(S.Clock()==I && N.Clock()==I && std::abs(S.Elevation-N.Elevation)<1.e-8);
        assert(S.Azimuth>=0. && S.Azimuth<=360. && S.Fog<N.Fog && S.SunLux>=N.SunLux);
        assert(S.Wet==0. && N.Wet==1. && S.Lamps>=0. && S.Lamps<=1.);
        assert(!S.Lamps || S.Headlights);
        const auto Dry=Meter(S,false), Wet=Meter(N,false), Bay=Meter(N,true);
        assert(Dry.MinEV+8.f<=Dry.MaxEV && Dry.MinEV>=-5.f && Dry.MaxEV<=17.f);
        assert(Wet.Saturation<Dry.Saturation && Wet.Bloom>Dry.Bloom && Wet.Bias>Dry.Bias);
        assert(Bay.MinEV==4.6f && Bay.MaxEV==7.6f && Bay.Saturation==.94f && Bay.Bias<0);
        const auto Next=Meter(Sample((I+1)/60.,0.),false);
        assert(std::abs(Next.MaxEV-Dry.MaxEV)<.15f);
    }
    assert(C.Read().SunLux==65000. && C.Read().Lamps==0.);
    assert(Meter(Sample(.5,0.),false).MaxEV<Meter(Sample(13.,0.),false).MinEV+2.f);
    // Независимые топоцентрические координаты без рефракции, см. Docs/Sun.md.
    struct Reference { int Minute; double Elevation, Azimuth; };
    constexpr Reference ReferenceDay[]={
        {0,-21.40446,338.20557}, {30,-22.54638,346.14505}, {387,-.81004,74.83442},
        {720,34.76680,155.16872}, {780,36.81880,173.38373}, {1185,3.12323,278.64977},
        {1217,-.78490,285.56556}, {1240,-3.51663,290.58109}, {1320,-12.17937,308.63042}
    };
    for (const auto& Ref:ReferenceDay)
    {
        const auto Sky=Sample(Ref.Minute/60.,0.);
        assert(std::abs(Sky.Elevation-Ref.Elevation)<.01);
        assert(std::abs(std::remainder(Sky.Azimuth-Ref.Azimuth,360.))<.01);
    }
    assert(std::abs(Sample(13.+21./60.+19./3600.,0.).Azimuth-180.)<.01);
    for (auto PhaseId:{Phase::Sunset,Phase::Dawn})
    {
        Climate Horizon;
        Horizon.Reset(PhaseId,false);
        assert(std::abs(Horizon.Read().Elevation+.833)<.065);
    }
    const auto Before=Sample(24.-1.e-5,0.), After=Sample(1.e-5,0.);
    assert(std::abs(Before.Elevation-After.Elevation)<.001);
    assert(std::abs(Before.Azimuth-After.Azimuth)<.001);
    for (const int Hz : {24,30,60,120,144})
    {
        C.Reset(Phase::Day,false);
        for (int Step=0;Step<5;++Step)
        {
            const auto A=C.Read();
            C.Next(); C.ToggleWet();
            assert(C.Read().Hour==A.Hour && C.Read().Wet==A.Wet);
            double Last=A.Elevation;
            for(int I=0;I<10*Hz;++I)
            {
                C.Tick(1./Hz);
                const auto S=C.Read();
                assert(std::abs(S.Elevation-Last)<1.);
                Last=S.Elevation;
            }
            assert(!C.Tick(1./Hz) && C.Read().Clock()==Minutes[(Step+1)%5]);
            assert(C.Read().Wet==double((Step+1)%2));
        }
        C.ToggleNight(); C.Tick(2.); C.ToggleWet(); C.Tick(.7);
        const auto Mid=C.Read();
        C.ToggleNight(); C.ToggleWet();
        assert(std::abs(C.Read().Hour-Mid.Hour)<1e-10 && C.Read().Wet==Mid.Wet);
        C.Tick(20.);
        assert(C.Read().Clock()==780 && C.Read().Wet==1.);
    }
    std::cout<<"Weather OK, 1440 min, 24-144 Hz, five views, seamless midnight and reversals\n";
}
