// №78. Заброшенная студия. Стерео 48 кГц, очередь создаётся один раз на фазу.
#pragma once
#include "PosadkaSpoolRun.h"
#include "PosadkaOpenAirSound.h"

namespace PosadkaSpool::Foley
{
inline constexpr int BeatMs=int(Seconds*1000.+.5),LoopMs=int(Take::WashSeconds*1000.+.5);
inline constexpr int ListenMs=int(Take::ListenSeconds*1000.+.5);
inline constexpr int GapMs=int(Take::FirstGap*1000.+.5),ReturnMs=int(Take::LastGap*1000.+.5);
static_assert(BeatMs==2800 && ListenMs==4000 && GapMs==1500 && ReturnMs==2200);
inline int SpanMs(const Take& V)
{
    if (V.Now==Phase::Listen) return ListenMs;
    return V.Waiting() ? LoopMs:V.Parts()*BeatMs;
}

namespace Detail
{
namespace Cafe=PosadkaCafe::WindowSound;
using Cafe::Air;
using Cafe::Pcm;
using Cafe::Ms;
using Cafe::Noise;
using Cafe::Soft;
using PosadkaOpenAir::Foley::Detail::MixPcm;
using PosadkaOpenAir::Foley::Detail::Tap;
using PosadkaOpenAir::Foley::Detail::Rustle;

// Справа сквозит окно. Со стороны деки слышен привод и тихий шорох ленты.
inline Pcm Booth(int Span,int Cycle,bool Deck)
{
    Pcm Out(2*Ms*Span);
    const int Seed=(Cycle%4096)*8191;
    for (int Ch:{0,1})
    {
        Air Glass,Hiss,Belt;
        double Prev=0.;
        for (int N=4*Ms;N<(Span-4)*Ms;N+=4)
        {
            const double Wind=Glass.Band(Noise(N+Seed+Ch*13217),.0009,.043);
            const double Airflow=Wind*(Ch ? 1510.:988.);
            double Mechanism=0.;
            if (Deck)
            {
                const double Head=Hiss.Band(Noise(6423*Ch-Seed-N),.21,.91);
                const double Flywheel=Belt.Band(Noise(Seed-N-3997),.013,.11);
                Mechanism=(Ch ? .66:1.)*(232.*Head+961.*Flywheel);
            }
            const double Next=Soft(N-4*Ms,31*Ms)*Soft((Span-4)*Ms-N,43*Ms)*(Airflow+Mechanism);
            for (int I=0;I<4;++I)
                Out[2*(N+I)+Ch]=MixPcm(0,Prev+(Next-Prev)*I/4.);
            Prev=Next;
        }
    }
    return Out;
}

// Отдельные оси на стыках рельсов. От голоса или музыки метка не зависит.
// Вырезаем весь шум состава в паузе, включая хвосты ударов и дальнее эхо.
inline void Crossing(Pcm& Out,bool Deck)
{
    Pcm Rail(96*ListenMs);
    for (int At:{64,563,1091,2220,2685,3148,3616})
    {
        const double Pan=At<GapMs ? 1.25*At/GapMs-.85:.63-1.57*(At-ReturnMs)/(ListenMs-ReturnMs);
        Tap(Rail,At,Pan,.94,103.);
        Tap(Rail,At+13,Pan,.38,761.,true);
        Tap(Rail,At+121,Pan+.035,.81,78.);
        Tap(Rail,At+126,Pan+.035,.32,619.,true);
    }
    for (int Ch:{0,1})
    {
        Air Wheel,Brake,Speaker;
        for (int N=4*Ms;N<(ListenMs-4)*Ms;++N)
        {
            const auto Rumble=Wheel.Band(Noise(N+Ch*3521),.0004,.017);
            const auto Grind=Brake.Band(Noise(61497-N+Ch*9433),.027,.24);
            const double Pan=N<GapMs*Ms ? double(N)/(GapMs*Ms):double(ListenMs*Ms-N)/((ListenMs-ReturnMs)*Ms);
            const double Carriage=(Ch ? .41+.65*Pan:1.04-.62*Pan)*(18400.*Rumble+1720.*Grind);
            const double Gate=N<GapMs*Ms ? Soft(GapMs*Ms-N,41*Ms):Soft(N-ReturnMs*Ms,25*Ms);
            const double Edge=Soft(N-4*Ms,46*Ms)*Soft((ListenMs-4)*Ms-N,54*Ms);
            const int K=2*N+Ch;
            // У головки магнитофона остаются низкие частоты, динамик телефона их срезает.
            const double Signal=Carriage+Rail[K];
            const double Heard=Deck ? 1.17*Speaker.Band(Signal,.002,.52):2.19*Speaker.Band(Signal,.029,.44);
            Out[K]=MixPcm(Out[K],Gate*Edge*Heard);
        }
    }
}
}

// Ответ из будки. Антон бьёт по трубе дважды через 370 мс.
// Тембр отличается от звона упавшего ключа в гостинице.
inline void Answer(Detail::Pcm& Out,int At=90)
{
    if (At<0 || size_t(At)>=Out.size()/96) return;
    static const auto Clip=[]
    {
        Detail::Pcm Pair(96*672);
        for (int I:{0,370})
        {
            const double Weight=I ? .92:1.;
            Detail::Tap(Pair,I,.34,.59*Weight,531.,true);
            Detail::Tap(Pair,I+18,.37,.16*Weight,183.);
        }
        return Pair;
    }();
    const auto Offset=size_t(At)*96,Count=std::min(Clip.size(),Out.size()-Offset);
    for (size_t I=0;I<Count;++I) Out[Offset+I]=Detail::MixPcm(Out[Offset+I],Clip[I]);
}

// №91. За стеной Царёв повторяет условный стук Антона. Утюг отвечает
// по одному удару на нажатие. При точном ответе отзывается дальняя стена.
inline Detail::Pcm Knock(int CueIndex)
{
    if (CueIndex<1 || CueIndex>4) return {};
    Detail::Pcm Out(96*(CueIndex==1 ? 800:CueIndex==3 ? 600:280));
    if (CueIndex==1) Answer(Out);
    else if (CueIndex==4)
    {
        // Скользящий удар по обивке, без звонкого отзвука.
        Detail::Tap(Out,0,-.54,.43,98.);
        Detail::Rustle(Out,4,153,-.55,.51);
    }
    else
    {
        Detail::Tap(Out,0,-.54,.71,531.,true);
        if (CueIndex==3)
        {
            // Слегка приглушённое отражение одиночного удара справа.
            const auto Direct=Out;
            double Wall=0.;
            for (int I=0;I<254*Detail::Ms;++I)
            {
                Wall+=.11*(Direct[2*I]-Wall);
                const int K=2*(I+157*Detail::Ms);
                Out[K]=Detail::MixPcm(Out[K],.18*Wall);
                Out[K+1]=Detail::MixPcm(Out[K+1],.34*Wall);
            }
        }
    }
    return Out;
}

inline std::vector<int16_t> Sound(const Take& V)
{
    const int Span=SpanMs(V);
    if (!Span) return {};
    const bool Deck=V.Pick==1 && V.Recorded && !V.Waiting();
    auto Out=Detail::Booth(Span,V.WashCycle(),Deck);
    switch (V.Now)
    {
    case Phase::Entry:
        Detail::Rustle(Out,131,741,-.35,.61);
        Detail::Tap(Out,958,-.48,.48,182.);
        Detail::Tap(Out,1183,-.45,.23,365.);
        Detail::Rustle(Out,BeatMs+329,468,.46,.37);
        break;
    case Phase::Source:
        if (V.Pick==1)
        {
            Detail::Tap(Out,73,-.41,.58,186.);
            Detail::Tap(Out,141,-.41,.25,389.,true);
            Detail::Rustle(Out,156,343,-.44,.66);
        }
        if (!Deck)
        {
            Detail::Tap(Out,V.Pick==1 ? 945:111,.51,.33,385.);
            Detail::Rustle(Out,V.Pick==1 ? 982:124,209,.48,.39);
        }
        break;
    case Phase::Listen:
        Detail::Crossing(Out,Deck);
        break;
    case Phase::After:
        if (V.Caught) Answer(Out);
        Detail::Tap(Out,2*BeatMs+135,Deck ? -.43:.5,.38,Deck ? 187.:348.);
        Detail::Rustle(Out,3*BeatMs+224,502,-.37,.44);
        break;
    default:break;
    }
    return Out;
}
}
