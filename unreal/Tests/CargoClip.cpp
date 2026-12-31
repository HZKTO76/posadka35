// №72. План 1, шумы замков и выстрела, без участков с речью.
#include "PosadkaCargoSound.h"
#include "StarletCast.h"
#include "CargoReview.h"
#include <bit>
#include <cassert>
#include <cstdio>
#include <cstdlib>

int main()
{
    using namespace PosadkaCargo;
    static_assert(std::endian::native==std::endian::little);
    for (double At:{18.,20.,32.25})
    {
        const auto V=CargoReview::At(1,At).Cargo;
        assert(!V.Audible());
        const bool Shot=At>30.;
        assert(V.Now==(Shot ? Phase::After:Phase::Latch));
        assert(Shot ? V.Part()==1:V.Side==(At==18. ? 1:2));
        const auto Samples=Foley::Sound(V);
        const auto Offset=size_t(std::lround(V.T*48000))*2;
        const size_t Count=(Shot ? 2400:1200)*48*2;
        assert(Offset+Count<=Samples.size() && Offset==(Shot ? Count:0));
        int Peak=0;
        for (size_t I=Offset;I<Offset+Count;++I) Peak=std::max(Peak,std::abs(int(Samples[I])));
        assert(Peak>0 && Peak<32767);
        if (std::fwrite(Samples.data()+Offset,sizeof(int16_t),Count,stdout)!=Count) std::abort();
    }
    return std::fflush(stdout)!=0;
}
