// №71. Две немые паузы с шумами в маршруте 1. Время игры 10,0–11,8 и 24,6–27,0.
#include "PosadkaRelaySound.h"
#include <bit>
#include <cassert>
#include <cstdio>
#include <cstdlib>

int main()
{
    using namespace PosadkaRelay;
    static_assert(std::endian::native==std::endian::little);
    Reading B;
    while (B.Page<71) assert(B.Record(1,true));
    B.FlightStub=true;
    B.ShowNotice=1;
    Take V;
    V.Begin(B,{});
    const auto Write=[&](int Millis)
    {
        assert(!V.Audible());
        auto Samples=Foley::Sound(V);
        const size_t Count=size_t(Millis)*48*2;
        assert(Count<=Samples.size());
        int Peak=0;
        for (size_t I=0;I<Count;++I) Peak=std::max(Peak,std::abs(int(Samples[I])));
        assert(Peak>0 && Peak<32767);
        if (std::fwrite(Samples.data(),sizeof(int16_t),Count,stdout)!=Count) std::abort();
    };
    for (int Tick=1;Tick<=27*120;++Tick)
    {
        V.Advance(1./120.,Tick==1200 || Tick==2952 ? 1:0,Tick==1416);
        if (Tick==1200)
        {
            assert(V.Now==Phase::Listen && V.Band==V.Code);
            Write(1800);
        }
        if (Tick==2952)
        {
            assert(V.Now==Phase::Answer && V.Pick==1);
            Write(Foley::BeatMs);
        }
    }
    assert(V.Say().Actor==Voice::Tsarev);
    return std::fflush(stdout)!=0;
}
