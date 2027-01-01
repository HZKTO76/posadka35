// №88. Генераторы игры, стерео 48 кГц. В ролик попадут 15–37 с до следующего диалога.
#include "RotorReview.h"
#include "PosadkaRotorSound.h"
#include <bit>
#include <cassert>
#include <cstdio>

int main()
{
    static_assert(std::endian::native==std::endian::little);
    using namespace PosadkaRotor;
    constexpr int Hz=120,Plan=1,End=37*Hz,Samples=2*48000/Hz;
    auto N=RotorReview::Start(Plan);
    auto& V=N.Rotor;
    std::vector<int16_t> Out(End*Samples),Bed,Effect;
    int Offset=0,Position=0,Played=0;
    for (int Tick=0;Tick<End;++Tick)
    {
        if (!V.T)
        {
            Bed=Foley::Sound(V);
            Offset=0;
            if (V.Now==Phase::Call)
            {
                assert(V.Smooth && Tick==34*Hz);
                Effect=Foley::Response(true);
                ++Played;
            }
        }
        assert(Offset+Samples<=int(Bed.size()));
        for (int I=0;I<Samples;++I)
        {
            const int Echo=Position<int(Effect.size()) ? Effect[Position++]:0;
            Out[Tick*Samples+I]=Foley::Detail::MixPcm(Bed[Offset++],Echo);
        }
        RotorReview::Next(N,Plan,Tick,Hz);
    }
    assert(Played==1 && V.Now==Phase::Call && V.Part()==1 && Position==int(Effect.size()));
    for (int I=0;I<2*384;++I)
    {
        auto& S=Out[Out.size()-1-I];
        S=int16_t(S*((I/2)/384.));
    }
    return std::fwrite(Out.data(),sizeof(int16_t),Out.size(),stdout)==Out.size() ? 0:1;
}
