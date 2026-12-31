// №74. От крыла до второго удара, план 1. Только шумы из игровой сцены.
#include "StarletCast.h"
#include "BackwaterReview.h"
#include "PosadkaBackwaterSound.h"
#include <bit>
#include <cassert>
#include <cstdio>

int main()
{
    using namespace PosadkaBackwater;
    static_assert(std::endian::native==std::endian::little);
    constexpr int StartMs=19650,EndMs=26650,PerMs=96;
    std::vector<int16_t> Mix((EndMs-StartMs)*PerMs);
    const auto Add=[&](int AtMs,const std::vector<int16_t>& Bed)
    {
        const int Offset=(AtMs-StartMs)*PerMs;
        for (int I=std::max(0,-Offset);I<int(Bed.size()) && Offset+I<int(Mix.size());++I)
        {
            const int Sum=int(Mix[Offset+I])+Bed[I];
            assert(std::abs(Sum)<32767);
            Mix[Offset+I]=int16_t(Sum);
        }
    };
    for (int At:{18000,20400,21850})
    {
        const auto V=BackwaterReview::At(1,.001*At).Backwater;
        assert(V.T==0. && V.Now==(At==18000 ? Phase::Final:At==20400 ? Phase::Brace:Phase::Splash));
        Add(At,Foley::Sound(V));
        if (V.Now==Phase::Splash)
        {
            assert(V.Pick==1 && std::abs(V.PressAt-.9)<1.e-6);
            Add(20400+int(std::lround(V.PressAt*1000)),Foley::Belt());
        }
    }
    for (int J=0;J<EndMs-StartMs;J+=50)
    {
        const auto A=Mix.begin()+J*PerMs;
        assert(std::any_of(A,A+50*PerMs,[](int16_t X){return X!=0;}));
    }
    return std::fwrite(Mix.data(),sizeof(int16_t),Mix.size(),stdout)!=Mix.size() || std::fflush(stdout)!=0;
}
