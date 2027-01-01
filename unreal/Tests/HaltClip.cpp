// №79. Один непрерывный фрагмент на реальных тактах сценария.
// Шумы из игрового микшера. Речевые слоты пусты до поставки записи.
#include "StarletCast.h"
#include "HaltReview.h"
#include "PosadkaHaltSound.h"
#include <bit>
#include <cstdio>

int main(int argc,char** argv)
{
    static_assert(std::endian::native==std::endian::little);
    using namespace PosadkaHalt;
    const bool Short=argc==2 && std::string_view(argv[1])=="--sound";
    if (!Short && argc!=1) return 2;
    constexpr int Begin=2592,Join=3024,PerTick=48000/120;
    const int End=Short ? Join:3744;
    std::vector<int16_t> Bed;
    auto N=HaltReview::At(5,21.6);
    int Start=0,Frames=0;
    for (int Tick=Begin;Tick<End;++Tick)
    {
        const auto& V=N.Halt;
        if (Tick==Begin || Tick==Join)
        {
            assert(V.Pick==3 && V.Called && V.Caught && V.T==0.);
            assert((Tick==Begin && V.Now==Phase::Listen) ||
                   (Tick==Join && V.Now==Phase::After));
            Start=Tick;Bed=Foley::Sound(V);
        }
        for (int I=0;I<PerTick;++I)
        {
            const int From=(Tick-Start)*PerTick+I;
            const int In=(Tick-Begin)*PerTick+I,Left=(End-Tick)*PerTick-I-1;
            const double Fade=std::min(1.,std::min(In,Left)/384.);
            const int16_t LR[]={int16_t(Bed.at(2*From)*Fade),int16_t(Bed.at(2*From+1)*Fade)};
            if (std::fwrite(LR,sizeof(LR),1,stdout)!=1) return 1;
            ++Frames;
        }
        HaltReview::Next(N,5,Tick,120);
    }
    assert(Frames==(Short ? 172800:460800));
}
