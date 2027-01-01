// №87, план 29. Шумы игры в стерео PCM16 LE 48 кГц вне UE.
// Сигналы Утюга звучат поверх салюта в момент точного нажатия.
#include "RoccoReview.h"
#include "PosadkaRoccoSound.h"
#include <bit>
#include <cassert>
#include <cstdio>

int main()
{
    static_assert(std::endian::native==std::endian::little);
    using namespace PosadkaRocco;
    constexpr int Hz=120,Plan=29,Start=23*Hz,End=RoccoReview::Ticks;
    constexpr int Samples=2*48000/Hz;
    static_assert(End==43*Hz);
    auto N=RoccoReview::Start(Plan);
    auto& V=N.Rocco;
    assert(V.Signal==7);
    std::vector<int16_t> Out(End*Samples),Bed,Effect;
    int Offset=0,Position=0,Played=0;
    for (int Tick=0;Tick<End;++Tick)
    {
        const auto Expected=Tick<12*Hz ? Phase::Entry:Tick<14*Hz ? Phase::Choice:
            Tick<Start ? Phase::Source:Tick<29*Hz ? Phase::Listen:
            Tick<41*Hz ? Phase::After:Phase::Review;
        assert(V.Now==Expected && V.Pick==(Tick<14*Hz ? 0:3));
        if (!V.T)
        {
            Bed=Foley::Sound(V);
            Offset=0;
        }
        const int Before=int(V.Hit>=0.)+int(V.Second>=0.);
        RoccoReview::Next(N,Plan,Tick,Hz);
        const int After=int(V.Hit>=0.)+int(V.Second>=0.);
        if (After>Before)
        {
            ++Played;
            assert(Played==After && Tick==Start+(Played==1 ? 26:37)*Hz/10);
            assert(Position==int(Effect.size()));
            Effect=Foley::Response(V.Pick,Played);
            Position=0;
        }
        assert(Offset+Samples<=int(Bed.size()));
        for (int I=0;I<Samples;++I)
        {
            const int Echo=Position<int(Effect.size()) ? Effect[Position++]:0;
            Out[Tick*Samples+I]=Foley::Detail::MixPcm(Bed[Offset++],Echo);
        }
    }
    assert(Played==2 && V.Ready() && V.Matched && Out.size()==43000*96);
    for (int I=0;I<2*384;++I)
    {
        auto& S=Out[Out.size()-1-I];
        S=int16_t(S*((I/2)/384.));
    }
    return std::fwrite(Out.data(),sizeof(int16_t),Out.size(),stdout)==Out.size() ? 0:1;
}
