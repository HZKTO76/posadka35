// №90. Шумы с той же стереодорожки, что поступает в очередь клиента.
#include "PosadkaPardonSound.h"
#include <cassert>
#include <cstdio>
#include <limits>

namespace
{
using namespace PosadkaPardon;
void Boundaries()
{
    Take V;
    V.Rescue=1;V.Cut(Phase::Scan);
    V.Advance(.02,2,false);
    const auto Mix=Foley::Sound(V);
    V.Analyse(Mix);
    for (int Ms:Foley::Chimes)
    {
        const size_t I=Ms/50;
        assert(V.Peaks[I]>.5 && V.Peaks[I]>V.Peaks[I-1]);
    }
    V.Analyse(std::span<const int16_t>(Mix).first(Mix.size()-1));
    for (float H:V.Peaks) assert(!H);
    for (int Sample=0;Sample<3;++Sample) for (double T:{0.,1.6499,1.65,1.6501,3.,31.})
    {
        auto W=V;W.Sample=Sample;W.T=T;
        W.Advance(.01,0,true);
        assert(W.Heard==(T>=1.65 && Sample==1));
        assert((W.Now==Phase::Clue)==W.Heard && (W.Hint>0.)!=W.Heard);
    }
    for (const double Dt:{0.,-.05,std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::infinity()})
        for (char Key:Order::Codes)
        {
            Take W;
            static_cast<Order&>(W)=Order::From(Order::Codes.find(Key));
            const auto Before=W.Progress();
            W.Advance(Dt,1,true,true);
            assert(W.Progress()==Before && !W.Held && !W.T && !W.Clock);
        }
    V.Cut(Phase::Pass);V.Pick=1;
    V.Advance(99.,0,true);assert(V.Held==.1);
    V.Advance(.1,0,false);assert(!V.Held);
    V.Cut(Phase::Call);
    V.Advance(90.,0,false);assert(V.Part()==1 && V.T==Seconds);
}

template<class Precision>
void Check(int Hz)
{
    const double Dt=Precision(1./Hz);
    Take V;V.Rescue=3;V.Cut(Phase::Scan);
    V.Advance(Dt,2,false);
    for (int I=0;I<Hz*4;++I)
    {
        auto W=V;
        W.Advance(Dt,0,true);
        if (W.Heard)
        {
            assert(I==int(std::ceil(1.65*Hz)) && W.Now==Phase::Clue);
            V=W;
            break;
        }
        V.Advance(Dt,0,false);
    }
    assert(V.Heard && V.Parts()==2);
    for (int I=0;I<Hz*6;++I) V.Advance(Dt,0,false);
    V.Advance(Dt,1,false);
    assert(V.Now==Phase::Message && V.Pick==1);
    for (int I=0;I<Hz*9;++I) V.Advance(Dt,0,false);
    for (int I=0;I<Hz/3;++I) V.Advance(Dt,0,true);
    for (int I=0;I<Hz/6;++I) V.Advance(Dt,0,false);
    assert(V.Now==Phase::Pass && V.Held<1.e-6);
    for (int I=0;I<Hz;++I)
    {
        assert(V.Now==Phase::Pass && std::abs(V.Held-double(I)/Hz)<1.e-6);
        V.Advance(Dt,0,true);
    }
    assert(V.Now==Phase::Trap && !V.WantsFriend());
    for (int I=0;I<Hz*12;++I) V.Advance(Dt,0,false);
    V.Advance(Dt,0,false,true);
    assert(V.Now==Phase::Raid && V.WantsFriend());
    for (int I=0;I<Hz*12;++I) V.Advance(Dt,0,false);
    assert(V.Ready());
    std::printf("%d,%zu,%d,%d,%.8f\n",Hz,8*sizeof(Precision),int(std::ceil(1.65*Hz)),Hz,V.Clock);
}
}
int main()
{
    Boundaries();
    std::puts("hz,step_bits,first_heard_frame,handoff_frames,clock_s");
    for (int Hz:{30,60,120})
    {
        Check<float>(Hz);
        Check<double>(Hz);
    }
}
