// №85, план 7. Полный стереомикс игровых шумов вне UE, PCM16 LE 48 кГц.
// Перемотка идёт во второй очереди. Кнопка гасит только эту очередь за 8 мс.
#include "GraceReview.h"
#include "PosadkaGraceSound.h"
#include <bit>
#include <cassert>
#include <cstdio>

int main()
{
    static_assert(std::endian::native==std::endian::little);
    using namespace PosadkaGrace;
    constexpr int Hz=120,Plan=7,Start=33*Hz,Press=Start+38*Hz/10;
    constexpr int PerTick=48000/Hz,End=594*Hz/10;
    static_assert(End==GraceReview::Ticks && Press==4416);
    auto N=GraceReview::Start(Plan);
    auto& V=N.Grace;
    assert(V.Signal==3);
    std::vector<int16_t> Out(End*PerTick*2),Bed;
    int Offset=0,Button=-1;
    for (int Tick=0;Tick<End;++Tick)
    {
        const Phase Expected=Tick<18*Hz ? Phase::Entry:Tick<21*Hz ? Phase::Choice:
            Tick<Start ? Phase::Source:Tick<384*Hz/10 ? Phase::Listen:
            Tick<564*Hz/10 ? Phase::After:Phase::Review;
        assert(V.Now==Expected && V.Pick==(Tick<21*Hz ? 0:1));
        if (!V.T)
        {
            Bed=Foley::Sound(V);
            Offset=0;
        }
        assert(Offset+2*PerTick<=int(Bed.size()));
        std::copy_n(Bed.begin()+Offset,2*PerTick,Out.begin()+Tick*PerTick*2);
        Offset+=2*PerTick;
        const bool Was=V.Matched;
        GraceReview::Next(N,Plan,Tick,Hz);
        if (!Was && V.Matched)
        {
            assert(Button<0 && std::abs(V.Hit-3.8)<1.e-6);
            Button=Tick;
        }
    }
    assert(Button==Press && V.Ready() && V.Matched && Out.size()==59400*96);
    const auto& Deck=Foley::Reels(GraceReview::Choice(Plan));
    const auto Echo=Foley::Click();
    for (int I=0;I<(Button-Start)*PerTick*2+768;++I)
    {
        auto& S=Out.at(Start*PerTick*2+I);
        const double Gain=std::min(1.,((Button-Start)*PerTick-I/2+384)/384.);
        S=Foley::Detail::MixPcm(S,Deck.at(I)*Gain);
    }
    for (size_t I=0;I<Echo.size();++I)
    {
        auto& S=Out.at(Button*PerTick*2+I);
        S=Foley::Detail::MixPcm(S,Echo[I]);
    }
    for (int I=0;I<2*384;++I)
    {
        auto& S=Out[Out.size()-1-I];
        S=int16_t(S*((I/2)/384.));
    }
    return std::fwrite(Out.data(),sizeof(int16_t),Out.size(),stdout)==Out.size() ? 0:1;
}
