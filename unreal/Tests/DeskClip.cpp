// №91. 57 секунд игровых шумов. ./DeskClip [план] > desk.s16
// В Choice удары по стене идут отдельно от непрерывного фона комнаты.
#include "DeskReview.h"
#include "PosadkaDeskSound.h"
#include <bit>
#include <cassert>
#include <charconv>
#include <cstdio>

int main(int argc,char** argv)
{
    static_assert(std::endian::native==std::endian::little);
    using namespace PosadkaDesk;
    constexpr int Hz=120,End=DeskReview::Ticks,Samples=2*48000/Hz;
    int Plan=24;
    if (argc>2) return 2;
    if (argc==2)
    {
        const std::string_view Arg=argv[1];
        const auto Last=Arg.data()+Arg.size();
        const auto [P,E]=std::from_chars(Arg.data(),Last,Plan);
        if (P!=Last || E!=std::errc{} || Plan<1 || Plan>DeskReview::Plans) return 2;
    }
    auto N=DeskReview::Start(Plan);
    auto& V=N.Desk;
    std::vector<int16_t> Out(End*Samples),Bed,Echo;
    size_t Offset=0,Position=0;
    int Cycle=-1,Copies=0,Knocks=0;
    Phase Prev=Phase::Idle;
    for (int Tick=0;Tick<End;++Tick)
    {
        if (Prev!=V.Now || Cycle!=V.WashCycle())
        {
            if (V.Now!=Phase::Choice) Echo.clear();
            Prev=V.Now;Cycle=V.WashCycle();
            Bed=Foley::Sound(V);
            Offset=0;
            if (V.Now==Phase::Copy)
            {
                assert(V.CopyHeld && Bed.size()==9*48000*2);
                ++Copies;
            }
        }
        if (V.ImpactCue)
        {
            assert(V.Now==Phase::Choice);
            Echo=PosadkaSpool::Foley::Knock(V.ImpactCue);
            assert(!Echo.empty());
            Position=0;
            ++Knocks;
        }
        assert(Offset+Samples<=Bed.size());
        for (int I=0;I<Samples;++I)
        {
            const auto Effect=Position<Echo.size() ? Echo[Position++]:0;
            Out[Tick*Samples+I]=Foley::Detail::MixPcm(Bed[Offset++],Effect);
        }
        DeskReview::Next(N,Plan,Tick,Hz);
    }
    assert(V.Ready());
    if (Plan==24) assert(Copies==1 && !Knocks && V.Pick==3);
    if (Plan==23) assert(!Copies && Knocks==3 && V.Matched);
    for (int I=0;I<2*384;++I)
    {
        auto& S=Out[Out.size()-1-I];
        S=int16_t(S*((I/2)/384.));
    }
    return std::fwrite(Out.data(),sizeof(int16_t),Out.size(),stdout)==Out.size() ? 0:1;
}
