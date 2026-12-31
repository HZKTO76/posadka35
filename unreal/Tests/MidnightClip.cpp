// №70. Ровно 78 кадров при 20 кадрах/с, от начала отсчёта до первой фразы.
#include "PosadkaMidnightSound.h"
#include <bit>
#include <cassert>
#include <cstdio>
#include <cstdlib>

int main()
{
    using namespace PosadkaMidnight;
    static_assert(std::endian::native==std::endian::little);
    Take V;
    V.Pick=1;
    V.Tsarev=true;
    V.Seen=3;
    V.Item=2;
    V.Cut(Phase::Count);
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
    Write(int(V.Target()*1000.));
    for (int I=1;I<=180;++I) V.Advance(1./120.,0,I==180);
    assert(V.Now==Phase::Broadcast && V.Sent==1);
    Write(Foley::BeatMs);
    return std::fflush(stdout)!=0;
}
