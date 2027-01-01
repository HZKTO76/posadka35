// №83. Дубль из игровых шумов, стерео PCM16 LE 48 кГц. Нажатие E
// оттягивает диск по столешнице, пока Утюг отвлекает Гошу.
#include "WharfReview.h"
#include "PosadkaWharfSound.h"
#include <cassert>
#include <bit>
#include <cstdio>

int main()
{
    using namespace PosadkaWharf;
    static_assert(std::endian::native==std::endian::little);
    constexpr int Hz=120,PerTick=48000/Hz;
    constexpr int Start=24*Hz,Pass=Start+12*Hz/10,Press=Start+31*Hz/10,End=504*Hz/10;
    static_assert(End==WharfReview::Ticks);
    constexpr int Plan=9;
    auto N=WharfReview::Start(Plan);
    auto& V=N.Wharf;
    assert(V.Tape && V.Sample && V.Road==3);
    std::vector<int16_t> Out(End*PerTick*2),Bed;
    int Offset=0,Button=-1;
    for (int Tick=0;Tick<End;++Tick)
    {
        const Phase Expected=Tick<12*Hz ? Phase::Entry:Tick<15*Hz ? Phase::Choice:
            Tick<Start ? Phase::Source:Tick<294*Hz/10 ? Phase::Listen:
            Tick<474*Hz/10 ? Phase::After:Phase::Review;
        assert(V.Now==Expected && V.Pick==(Tick<15*Hz ? 0:3));
        if (!V.T)
        {
            Bed=Foley::Sound(V);
            Offset=0;
        }
        assert(Offset+2*PerTick<=int(Bed.size()));
        std::copy_n(Bed.begin()+Offset,2*PerTick,Out.begin()+Tick*PerTick*2);
        Offset+=2*PerTick;
        const bool Was=V.Matched;
        WharfReview::Next(N,Plan,Tick,Hz);
        assert(V.Passed==(Tick>=Pass));
        if (!Was && V.Matched)
        {
            assert(Button<0 && std::abs(V.Hit-3.1)<1.e-6);
            Button=Tick;
        }
    }
    assert(Button==Press && V.Ready() && V.Matched && Out.size()==50400*96);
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
