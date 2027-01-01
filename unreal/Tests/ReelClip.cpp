// №80. Монтаж плана 9 на тактах сценария. Только шумы игрового микшера.
// Отдельный затвор приходит с того же нажатия E, что и снимок в игре.
#include "PosadkaStarlet.h"
#include "PosadkaReelSound.h"
#include <cassert>
#include "ReelReview.h"
#include <bit>
#include <cstdio>

int main(int argc,char** argv)
{
    static_assert(std::endian::native==std::endian::little);
    using namespace PosadkaReel;
    const bool Short=argc==2 && std::string_view(argv[1])=="--sound";
    if (!Short && argc!=1) return 2;
    constexpr int Plan=9,PerTick=48000/120,FlashStart=2760,AfterStart=3192;
    const int Begin=Short ? FlashStart:2400,End=Short ? AfterStart:3912;
    auto N=ReelReview::At(Plan,Begin/120.);
    auto& V=N.Reel;
    std::vector<int16_t> Out((End-Begin)*PerTick*2),Bed;
    int From=0,Shutter=-1;
    for (int Tick=Begin;Tick<End;++Tick)
    {
        assert(V.Caught && V.Pick==3 && V.Stub);
        assert(V.Now==(Tick<FlashStart ? Phase::Source:Tick<AfterStart ? Phase::Flash:Phase::After));
        if (Tick==Begin || Tick==FlashStart || Tick==AfterStart)
        {
            Bed=Foley::Sound(V);
            From=int(std::lround(V.T*48000.))*2;
            assert(From==(V.Now==Phase::Source ? 6000*96:0));
        }
        const int At=(Tick-Begin)*PerTick*2;
        assert(From+2*PerTick<=int(Bed.size()));
        std::copy_n(Bed.begin()+From,2*PerTick,Out.begin()+At);
        From+=2*PerTick;
        const bool Was=V.Shot;
        ReelReview::Next(N,Plan,Tick,120);
        if (!Was && V.Shot)
        {
            assert(Shutter<0 && V.Showing());
            Shutter=Tick;
        }
    }
    assert(Shutter==2928 && Out.size()==(Short ? 691200:2419200)/sizeof(int16_t));
    const auto Camera=Foley::Click();
    const int Offset=(Shutter-Begin)*PerTick*2;
    for (size_t I=0;I<Camera.size();++I)
    {
        auto& S=Out.at(Offset+I);
        S=Foley::Detail::MixPcm(S,Camera[I]);
    }
    for (int I=0;I<2*384;++I)
    {
        const double Gain=(I/2)/384.;
        Out[I]=int16_t(Out[I]*Gain);
        auto& Last=Out[Out.size()-1-I];
        Last=int16_t(Last*Gain);
    }
    return std::fwrite(Out.data(),sizeof(int16_t),Out.size(),stdout)==Out.size() ? 0:1;
}
