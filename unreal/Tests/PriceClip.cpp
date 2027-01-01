// №84, план 5. Утюг записывает объяснение, Царёв отвечает на повторный
// вызов. Полный стереомикс игровых шумов вне UE, PCM16 LE 48 кГц.
#include "PriceReview.h"
#include "PosadkaPriceSound.h"
#include <bit>
#include <cassert>
#include <cstdio>

int main()
{
    static_assert(std::endian::native==std::endian::little);
    using namespace PosadkaPrice;
    constexpr int Hz=120,Plan=5,Start=33*Hz,Press=Start+36*Hz/10;
    constexpr int PerTick=48000/Hz,End=594*Hz/10;
    static_assert(End==PriceReview::Ticks);
    auto N=PriceReview::Start(Plan);
    auto& V=N.Price;
    assert(V.Signal==2);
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
        PriceReview::Next(N,Plan,Tick,Hz);
        if (!Was && V.Matched)
        {
            assert(Button<0 && std::abs(V.Hit-3.6)<1.e-6);
            Button=Tick;
        }
    }
    assert(Button==Press && V.Ready() && V.Matched && Out.size()==59400*96);
    const auto Echo=Foley::Click();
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
