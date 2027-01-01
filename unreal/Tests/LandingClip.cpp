// №89. Полный 72-секундный прогон. Игровые шумы, без пробного сигнала и речи.
#include "LandingReview.h"
#include "PosadkaLandingSound.h"
#include <bit>
#include <cassert>
#include <cstdio>

int main()
{
    static_assert(std::endian::native==std::endian::little);
    using namespace PosadkaLanding;
    constexpr int Hz=120,Plan=35,End=LandingReview::Ticks,Samples=2*48000/Hz;
    auto N=LandingReview::Start(Plan);
    auto& V=N.Landing;
    std::vector<int16_t> Out(End*Samples),Bed;
    size_t Offset=0;
    int Cycle=-1,Throws=0;
    Phase Prev=Phase::Idle;
    for (int Tick=0;Tick<End;++Tick)
    {
        if (Prev!=V.Now || Cycle!=V.WashCycle())
        {
            Prev=V.Now;Cycle=V.WashCycle();
            Bed=Foley::Sound(V);
            Offset=0;
            if (V.Now==Phase::Pull)
            {
                assert(Tick==5220 && V.Signal==3 && V.Pick==3);
                ++Throws;
            }
        }
        assert(Offset+Samples<=Bed.size());
        std::copy_n(Bed.data()+Offset,Samples,Out.data()+Tick*Samples);
        Offset+=Samples;
        LandingReview::Next(N,Plan,Tick,Hz);
    }
    assert(Throws==1 && V.Ready() && Cycle==2);
    for (int I=0;I<2*384;++I)
    {
        auto& S=Out[Out.size()-1-I];
        S=int16_t(S*((I/2)/384.));
    }
    return std::fwrite(Out.data(),sizeof(int16_t),Out.size(),stdout)==Out.size() ? 0:1;
}
