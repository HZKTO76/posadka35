// №90. Полный 75-секундный прогон. Игровые шумы, без пробного сигнала и речи.
#include "PardonReview.h"
#include "PosadkaPardonSound.h"
#include <bit>
#include <cassert>
#include <cstdio>

int main()
{
    static_assert(std::endian::native==std::endian::little);
    using namespace PosadkaPardon;
    constexpr int Hz=120,Plan=31,End=PardonReview::Ticks,Samples=2*48000/Hz;
    auto N=PardonReview::Start(Plan);
    auto& V=N.Pardon;
    std::vector<int16_t> Out(End*Samples),Bed;
    size_t Offset=0;
    int Cycle=-1,Sample=-1,Clocks=0;
    Phase Prev=Phase::Idle;
    for (int Tick=0;Tick<End;++Tick)
    {
        if (Prev!=V.Now || Cycle!=V.WashCycle() || Sample!=V.Sample)
        {
            Prev=V.Now;Cycle=V.WashCycle();Sample=V.Sample;
            Bed=Foley::Sound(V);
            Offset=0;
            if (V.Now==Phase::Scan && Sample==1)
            {
                assert(Tick==21*Hz);
                ++Clocks;
            }
        }
        assert(Offset+Samples<=Bed.size());
        std::copy_n(Bed.data()+Offset,Samples,Out.data()+Tick*Samples);
        Offset+=Samples;
        PardonReview::Next(N,Plan,Tick,Hz);
    }
    assert(Clocks==1 && V.Ready() && V.Heard && V.Pick==1 && Cycle==0);
    for (int I=0;I<2*384;++I)
    {
        auto& S=Out[Out.size()-1-I];
        S=int16_t(S*((I/2)/384.));
    }
    return std::fwrite(Out.data(),sizeof(int16_t),Out.size(),stdout)==Out.size() ? 0:1;
}
