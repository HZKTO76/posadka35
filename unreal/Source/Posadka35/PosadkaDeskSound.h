// №91. Две комнаты допроса, ручка, протокол и ответ за стеной.
// PCM16 LE стерео 48 кГц. Нажатия E в Choice играют в отдельной очереди.
#pragma once
#include "PosadkaDeskRun.h"
#include "PosadkaPardonSound.h"
#include "PosadkaSpoolSound.h"

namespace PosadkaDesk::Foley
{
inline constexpr int BeatMs=int(Seconds*1000.+.5),WashMs=Take::WashSeconds*1000;
inline constexpr int CopyMs=int(PosadkaPardon::OfferLength*1000.);
inline constexpr int ExampleMs=2400,FirstMs=150,SecondMs=520,StampMs=8600,DoorMs=8600;
static_assert(BeatMs==3000 && WashMs==6000 && CopyMs==3*BeatMs);
inline int SpanMs(const Take& V)
{
    if (V.Now==Phase::Copy) return CopyMs;
    return V.Waiting() ? WashMs:V.Parts()*BeatMs;
}

namespace Detail
{
using namespace PosadkaWharf::Foley::Detail;
using PosadkaPenthouse::Chime::AddAt;

// Тихий коридор за дверью справа. Два потолочных светильника
// дают гул сети. Отклик трубы остаётся слышен между фразами.
inline Pcm Office(int Span,int Cycle)
{
    Pcm Out(96*Span);
    const int Seed=(Cycle%4096)*8957;
    for (int Ch:{0,1})
    {
        Air Duct,Hall;
        double Prev=0.;
        for (int N=4*Ms;N<(Span-5)*Ms;N+=6)
        {
            const double T=double(N)/Rate;
            const double Vent=Duct.Band(Noise(N-Seed-1779*Ch),.002,.088);
            const double Draft=Hall.Band(Noise(Seed+N+19477),.056,.46);
            const double Hum=47.*std::sin(100.*Tau*T+.41*Ch)+18.*std::sin(50.*Tau*T);
            const double Fade=Soft(N-4*Ms,15*Ms)*Soft((Span-5)*Ms-N,26*Ms);
            const double Next=Fade*(Hum+916.*Vent+(Ch ? 243.:113.)*Draft);
            for (int K=0;K<6;++K) Out[2*(N+K)+Ch]=MixPcm(0,Prev+(Next-Prev)*K/6.);
            Prev=Next;
        }
    }
    return Out;
}

// OfferPlayback в UE берёт те же девять секунд вместе с доступными
// голосами №90. Автономная дорожка копирует только исходные шумы.
inline Pcm Offer()
{
    PosadkaPardon::Take Call;
    Call.Rescue=1;
    Call.Cut(PosadkaPardon::Phase::Call);
    const auto All=PosadkaPardon::Foley::Sound(Call);
    constexpr int Begin=int(PosadkaPardon::OfferStart*Rate)*2;
    return Pcm(All.begin()+Begin,All.end());
}

// В готовый бланк вписывают номер. Переход с одной строки на другую
// сопровождают пауза, короткое касание и смена направления штриха.
inline void File(Pcm& Out)
{
    for (int I=0;I<11;++I)
    {
        const int At=6100+I*136+(I>5 ? 322:0);
        const double Pan=.38-.036*(I%6);
        Place(Out,At,94,Pan,[=,Pen=Air{}](int N) mutable
        {
            const double Trace=Pen.Band(Noise(N+At*29),.16,.79);
            return Soft(N,7*Ms)*Soft(94*Ms-N,24*Ms)*1420.*Trace;
        });
    }
    Tap(Out,StampMs,.29,.49,103.);
    Tap(Out,StampMs+42,.32,.31,242.,true);
    Tap(Out,StampMs+177,.31,.17,411.);
}

inline void ExitRoom(Pcm& Out)
{
    Rustle(Out,12,529,-.26,.97);
    Tap(Out,117,-.21,.49,104.);
    Tap(Out,164,.05,.19,83.);
    Tap(Out,6100,.61,.36,814.,true);
    Tap(Out,6190,.56,.21,419.);
    Sole(Out,6600,.17,.91);
    Sole(Out,7100,.35,.84);
    Sole(Out,7600,.51,.69);
    Tap(Out,DoorMs,.56,.79,92.);
    Tap(Out,DoorMs+24,.53,.41,261.);
    Tap(Out,DoorMs+89,.36,.19,774.,true);
}
}

inline Detail::Pcm Sound(const Take& V)
{
    using namespace Detail;
    const int Span=SpanMs(V);
    if (!Span) return {};
    if (V.Now==Phase::Copy) return Offer();
    auto Out=Office(Span,47*int(V.Now)+V.WashCycle());
    switch (V.Now)
    {
    case Phase::Entry:
    {
        PosadkaSpool::Foley::Answer(Out,ExampleMs);
        Rustle(Out,5000,611,.24,.69);
        // Place ограничен десятью секундами. Дальний шорох пишем отдельно.
        Pcm Page(96*1100);
        Rustle(Page,0,827,.21,.78);
        AddAt(Out,14000,Page);
        break;
    }
    case Phase::Answer:
        if (V.Pick==1 && !V.Matched)
        {
            const auto TapOnce=PosadkaSpool::Foley::Knock(2);
            AddAt(Out,FirstMs,TapOnce);
            AddAt(Out,SecondMs,TapOnce);
        }
        if (V.Pick==3) File(Out);
        break;
    case Phase::Exit:ExitRoom(Out);break;
    default:break;
    }
    return Out;
}
}
