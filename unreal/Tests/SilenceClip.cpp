// №76. Гул из пульта, связка ключей и разрыв цепи. Без дублей и музыки.
// Внешний экспорт режет по тактам ввода. Частота совпадает с микшером проекта.
#include "StarletCast.h"
#include "SilenceReview.h"
#include "PosadkaSilenceSound.h"
#include <bit>
#include <cstdio>

int main()
{
    static_assert(std::endian::native==std::endian::little);
    using namespace PosadkaSilence;
    constexpr int PerTick=48000/120;
    auto N=SilenceReview::Start(2);
    std::vector<int16_t> Bed;
    int Start=-1,Frames=0;
    for (int Tick=0;Tick<3288;++Tick)
    {
        const auto& V=N.Silence;
        if ((Tick>=1296 && Tick<1872) || Tick>=2760)
        {
            const bool Second=Tick>=2760;
            if (Tick==1296 || Tick==1560 || Tick==2760)
            {
                assert((Tick==1296 && V.Now==Phase::Listen && V.Monitor==V.Motor) ||
                       (Tick==1560 && V.Now==Phase::Quiet && V.Muted) ||
                       (Tick==2760 && V.Now==Phase::After && V.Pick==2));
                Start=Tick;Bed=Foley::Sound(V);
            }
            const double Level=V.Now==Phase::Listen ? V.Gain():1.;
            for (int I=0;I<PerTick;++I)
            {
                const int From=(Tick-Start)*PerTick+I;
                const int In=(Tick-(Second ? 2760:1296))*PerTick+I;
                const int Left=(Second ? 3288:1872)*PerTick-Tick*PerTick-I-1;
                const double Fade=std::min(1.,std::min(In,Left)/384.);
                const int16_t LR[]={int16_t(Bed.at(2*From)*Level*Fade),int16_t(Bed.at(2*From+1)*Level*Fade)};
                if (std::fwrite(LR,sizeof(LR),1,stdout)!=1) return 1;
                ++Frames;
            }
        }
        SilenceReview::Next(N,2,Tick,120);
    }
    assert(Frames==441600);
}
