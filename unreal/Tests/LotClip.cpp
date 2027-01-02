// №77. Стереофон коридора и подсказки из игры, без озвучки.
// Один и тот же план и такты ввода для фонограммы и кадров.
#include "StarletCast.h"
#include "LotReview.h"
#include "PosadkaLotLines.h"
#include <bit>
#include <cstdio>

int main(int argc,char** argv)
{
    static_assert(std::endian::native==std::endian::little);
    using namespace PosadkaLot;
    if (argc==2 && std::string_view(argv[1])=="--compare")
    {
        const auto Tape=Dialogue::Compare([](auto&,const Dialogue::Line&){return false;});
        assert(Tape.size()==4*48000*2);
        return std::fwrite(Tape.data(),sizeof(int16_t),Tape.size(),stdout)==Tape.size() ? 0:1;
    }
    const bool Reaction=argc==2 && std::string_view(argv[1])=="--reaction";
    if (!Reaction && argc!=1) return 2;
    constexpr int PerTick=48000/120;
    auto N=LotReview::Start(3);
    std::vector<int16_t> Bed;
    int Start=-1,Frames=0;
    for (int Tick=0;Tick<(Reaction ? 4200:3144);++Tick)
    {
        const auto& V=N.Lot;
        if (Tick==1008 || Tick==1344 || Tick==2520)
        {
            assert((Tick==1008 && V.Now==Phase::Buzz && !V.Muted) ||
                   (Tick==1344 && V.Now==Phase::Reveal && V.Muted) ||
                   (Tick==2520 && V.Now==Phase::After && V.Pick==2 && V.Muted));
            Start=Tick;Bed=Foley::Sound(V);
        }
        const int Begin=Reaction ? (Tick<2352 ? 1680:Tick<3192 ? 2856:3864):
                                   (Tick<1344 ? 1008:Tick<2208 ? 1680:2520);
        const int End=Reaction ? (Tick<2352 ? 2352:Tick<3192 ? 3192:4200):
                                 (Tick<1344 ? 1344:Tick<2208 ? 2208:3144);
        if (Tick>=Begin && Tick<End)
        {
            const double Level=V.Now==Phase::Buzz && V.Muted ? .04:1.;
            for (int I=0;I<PerTick;++I)
            {
                const int From=(Tick-Start)*PerTick+I;
                const int In=(Tick-Begin)*PerTick+I,Left=(End-Tick)*PerTick-I-1;
                const double Fade=std::min(1.,std::min(In,Left)/384.);
                const int16_t LR[]={int16_t(Bed.at(2*From)*Level*Fade),int16_t(Bed.at(2*From+1)*Level*Fade)};
                if (std::fwrite(LR,sizeof(LR),1,stdout)!=1) return 1;
                ++Frames;
            }
        }
        LotReview::Next(N,3,Tick,120);
    }
    assert(Frames==(Reaction ? 537600:595200));
}
