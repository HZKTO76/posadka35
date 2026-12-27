// Осадки, абсолютные координаты, движение наблюдателя и инерция погоды.
#include "../Source/Posadka35/PosadkaDownpour.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace PosadkaRain;

int main(int N,char** Args)
{
    Field Rain;
    Rain.Init();
    Rain.Init();
    assert(Rain.Seeds.size()==Field::Count);
    View Shot{{6600.,-97560.,-120.},{.1,-.995,0.},{}};
    const auto Draw=[&](double Roof){
        int Count=0;
        Rain.Draw(Shot,[=](Point){return Roof;},[&](Quad Q){
            ++Count;
            assert(Q.Center.Z>Roof && Q.Alpha>0. && Q.Alpha<=1.);
            assert(std::abs(Q.Across.Dot(Q.Along))<1.e-6 && Q.Energy.X>0.);
            assert(std::abs((Q.Center-Shot.Eye).Dot(Q.Along))<1.e-6);
            assert(Q.Across.Squared()>.01 && Q.Along.Squared()>=Q.Across.Squared()-.00001);
        });
        return Count;
    };
    const int Full=Draw(-400.);
    assert(Full>400 && Full<2400 && Draw(0.)<Full && Draw(5000.)==0);
    Shot.Amount=.45;
    assert(Draw(-400.)>.25*Full && Draw(-400.)<.65*Full);
    Shot.Amount=0.;
    assert(Draw(-400.)==0);
    Shot.Beams[0]={Shot.Eye,{1,0,0},30.};
    Shot.Lights=1;
    assert(Shot.Warm(Shot.Eye+Point{200,20,0})>12.);
    assert(Shot.Warm(Shot.Eye+Point{200,160,0})==0.);
    assert(Shot.Warm(Shot.Eye+Point{-30,0,0})==0.);
    View Sorted{};
    Sorted.Front={1.,0.,0.};
    for(int I=12;I>0;--I) Sorted.Nearest({{I*100.,0.,0.},{0.,0.,-1.},16.});
    assert(Sorted.Lights==8 && Sorted.Beams[0].Position.X==100. && Sorted.Beams[7].Position.X==800.);
    for(const int Hz:{24,30,60,120,144})
    {
        Rain.Seconds=0.;
        Rain.HasEye=false;
        PosadkaWeather::Climate Sky;
        Sky.ToggleRain();
        for(int I=0;I<4*Hz;++I)
        {
            Rain.Advance(1./Hz,Shot.Eye+Point{1250.*I/Hz,0,0});
            Sky.Tick(1./Hz);
        }
        assert(std::abs(Rain.Motion.X-1250.)<1.e-7);
        assert(std::abs(Rain.Seconds-4.)<1.e-8);
        const auto& D=Rain.Seeds[0];
        const Point Before=Rain.Offset(D,Shot.Eye);
        const Point After=Rain.Offset(D,Shot.Eye+Point{1,2,-3});
        assert((Before-After-Point{1,2,-3}).Squared()<1.e-10);
        Rain.Advance(1./Hz,Shot.Eye+Point{12000,0,0});
        assert(Rain.Motion.Squared()==0.);
        assert(Sky.Rain.Value()==1. && Sky.Film.Value()>.5 && Sky.Film.Value()<1.);
        Sky.ToggleRain();
        Sky.Tick(.5);
        const auto Amount=Sky.Rain.Value();
        Sky.ToggleRain();
        assert(Amount==Sky.Rain.Value() && Amount>0. && Amount<1.);
        Sky.Tick(5.);
        Sky.ToggleRain();
        Sky.Tick(4.);
        assert(Sky.Rain.Value()==0. && Sky.Read().Wet==1.);
        Sky.Reset(PosadkaWeather::Phase::Blue,false,true);
        Sky.ToggleWet();
        Sky.Tick(4.);
        assert(Sky.Rain.Value()==0. && Sky.Read().Wet==0.);
    }
    if(N==2)
    {
        std::ofstream File(Args[1],std::ios::binary);
        for (const auto& D:Rain.Seeds)
        {
            const float Seed[]={float(D.Origin.X),float(D.Origin.Y),float(D.Origin.Z),
                float(D.Velocity.X),float(D.Velocity.Y),float(D.Velocity.Z),
                float(D.Span),float(D.Tone),float(D.Threshold)};
            File.write(reinterpret_cast<const char*>(Seed),sizeof(Seed));
        }
        assert(File.good());
    }
    std::cout<<"Rain OK: "<<Full<<" streaks, cover, beam edges, world stability and 24-144 Hz\n";
}
