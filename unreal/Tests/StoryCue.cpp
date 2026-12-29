// c++ -std=c++20 -O2 unreal/Tests/StoryCue.cpp -o /tmp/StoryCue && /tmp/StoryCue
#include "../Source/Posadka35/PosadkaStoryCue.h"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace PosadkaStory;

int main()
{
    Cue Brake;
    assert(!Brake.Open() && Brake.Progress()==0.);
    for (double Dt:{0.,-1.,std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::infinity()})
    {
        assert(Brake.Advance(Dt,true)==Outcome::Waiting);
        assert(Brake.Time==0. && !Brake.Open());
    }

    // Нажатие на последней микросекунде до сигнала требует отпускания.
    Brake.Advance(.599999,false);
    assert(!Brake.Open());
    assert(Brake.Advance(.6,true)==Outcome::Waiting);
    assert(Brake.Open() && Brake.Progress()==0.);
    Brake.Advance(.01,false);
    Brake.Advance(.225,true);
    assert(std::abs(Brake.Progress()-.5)<1.e-9);
    Brake.Advance(std::numeric_limits<double>::quiet_NaN(),false);
    assert(std::abs(Brake.Progress()-.5)<1.e-9);
    Brake.Advance(.01,false);
    assert(Brake.Progress()==0.);
    assert(Brake.Advance(.449999,true)==Outcome::Waiting);
    assert(Brake.Advance(.000001,true)==Outcome::Success);
    assert(!Brake.Open() && Brake.Progress()==1.);
    assert(Brake.Advance(4.,false)==Outcome::Success);

    Brake.Reset();
    Brake.Advance(2.15,false);
    assert(Brake.Advance(1.,true)==Outcome::Success && Brake.Time==2.6);
    // DeltaSeconds в UE приходит во float, в том числе в последнем кадре.
    Brake.Reset();
    Brake.Advance(2.15f,false);
    assert(Brake.Advance(.45f,true)==Outcome::Success);
    Brake.Reset();
    Brake.Advance(2.150001,false);
    assert(Brake.Advance(1.,true)==Outcome::Miss && Brake.Time==2.6);
    assert(!Brake.Open() && Brake.Progress()==0.);
    assert(Brake.Advance(1.,true)==Outcome::Miss);
    Brake.Reset();
    assert(Brake.Advance(3.,true)==Outcome::Miss);

    for (int Hz:{30,60,120})
    {
        Brake.Reset();
        const double Dt=1./Hz;
        const int Lead=Hz*3/5;
        for (int I=0;I<Lead;++I)
        {
            assert(!Brake.Open());
            assert(Brake.Advance(Dt,false)==Outcome::Waiting);
        }
        assert(Brake.Open());
        const int Frames=(Hz*45+99)/100;
        for (int I=1;I<Frames;++I) assert(Brake.Advance(Dt,true)==Outcome::Waiting);
        assert(Brake.Advance(Dt,true)==Outcome::Success);
        assert(std::abs(Brake.Time-1.05)<1.e-9);
        Brake.Reset();
        const int End=Hz*13/5;
        for (int I=1;I<End;++I) assert(Brake.Advance(Dt,true)==Outcome::Waiting);
        assert(Brake.Progress()==0. && Brake.Advance(Dt,true)==Outcome::Miss);
        std::printf("%d Hz: hold %d frames, timeout %d frames\n",Hz,Frames,End);
    }
}
