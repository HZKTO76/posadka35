// №90. Площадь, три фрагмента из телефона, передача диска и аресты.
// Стерео PCM16 LE 48 кГц. Внешних записей в генераторе нет.
#pragma once
#include "PosadkaPardonRun.h"
#include "PosadkaPenthouseChime.h"
#include "PosadkaSilenceSound.h"

namespace PosadkaPardon::Foley
{
inline constexpr int BeatMs=int(Seconds*1000.+.5),WashMs=Take::WashSeconds*1000;
using PosadkaPenthouse::Chime::ScanMs;
using PosadkaPenthouse::Chime::Chimes;
inline constexpr int CallMs=10000;
inline constexpr int LightsMs=6000,DoorMs=6000;
static_assert(BeatMs==3000 && WashMs==6000 && CallMs+ScanMs<=6*BeatMs);
inline int SpanMs(const Take& V)
{
    if (V.Now==Phase::Scan) return ScanMs;
    return V.Waiting() ? WashMs:V.Parts()*BeatMs;
}

namespace Detail
{
using namespace PosadkaWharf::Foley::Detail;
using PosadkaSilence::Foley::Detail::Idle;

// На площади слышны порывы ветра. За окнами пентхауса ветер
// слышен слабее, зато близко работает вентилятор у двери.
inline Pcm RoomTone(int Span,int Seed,bool Inside)
{
    Pcm Out(96*Span);
    for (int Ch:{0,1})
    {
        Air Wind,Draft,Duct;
        double Prev=0.;
        for (int N=4*Ms;N<(Span-5)*Ms;N+=6)
        {
            const double Raw=Noise(Seed+N+1705*Ch);
            const double Gust=Wind.Band(Raw,.000063,.00067);
            const double Street=Draft.Band(Raw,.001,.13);
            const double Fan=Duct.Band(Noise(5019+Seed-N),.052,.51);
            const double Fade=Soft(N-4*Ms,17*Ms)*Soft((Span-5)*Ms-N,22*Ms);
            const double Airflow=(941.+58022.*std::abs(Gust))*Street;
            const double Next=Fade*(Inside ? .42*Airflow+301.*Fan+56.*std::sin(Tau*97.*N/Rate):
                Airflow+107.*Fan);
            for (int I=0;I<6;++I) Out[2*(N+I)+Ch]=MixPcm(0,Prev+(Next-Prev)*I/6.);
            Prev=Next;
        }
    }
    return Out;
}

using PosadkaPenthouse::Chime::Bell;
using PosadkaPenthouse::Chime::AddAt;
inline Pcm Fragment(int Sample)
{
    auto Out=RoomTone(ScanMs,90331,true);
    if (Sample==0) Idle(Out,7,ScanMs-13,.34,877.,.72,189);
    if (Sample==1) AddAt(Out,0,Bell());
    if (Sample==2)
    {
        // Колёсные пары проходят стык, затем два ровных коротких звонка.
        for (int N=180;N<2700;N+=726)
        {
            Tap(Out,N,-.51,.18,87.);
            Tap(Out,N+113,-.46,.13,97.);
        }
        for (int At:{825,1325})
        {
            Tap(Out,At,.36,.39,1484.,true);
            Tap(Out,At+34,.41,.18,1836.,true);
        }
    }
    return Out;
}

inline void Police(Pcm& Out)
{
    // В темноте вспыхивают маячки. У машины слышны только двигатель,
    // замок двери, шаги и две защёлки браслетов.
    Idle(Out,LightsMs,11760,-.59,792.,.27,1191);
    Tap(Out,LightsMs+179,-.54,.33,384.,true);
    Tap(Out,LightsMs+651,-.53,.52,89.);
    Sole(Out,7113,-.47,.72);
    Sole(Out,7560,-.36,.94);
    Sole(Out,7940,-.23,1.04);
    Rustle(Out,8553,580,-.13,.77);
    Tap(Out,9270,-.07,.21,1354.,true);
    Tap(Out,9420,-.04,.22,1263.,true);
}

inline void Entry(Pcm& Out)
{
    for (int T:{2500,2670,2850})
    {
        Tap(Out,T,.51,.44,109.);
        Tap(Out,T+31,.26,.12,159.);
    }
    Tap(Out,DoorMs,.46,.32,639.,true);
    Rustle(Out,DoorMs+52,671,.51,.71);
    Tap(Out,DoorMs+712,.56,.44,123.);
    Sole(Out,7022,.44,.91);
    Sole(Out,7490,.32,1.);
    Sole(Out,7901,.21,.82);
    Rustle(Out,9150,561,-.38,.61);
}
}

inline Detail::Pcm Sound(const Take& V)
{
    using namespace Detail;
    const int Span=SpanMs(V);
    if (!Span) return {};
    if (V.Now==Phase::Scan) return Fragment(V.Sample);
    auto Out=RoomTone(Span,7919*int(V.Now)+2017*V.WashCycle(),V.WantsFriend());
    switch (V.Now)
    {
    case Phase::Call:
        Tap(Out,67,.37,.19,469.);
        AddAt(Out,CallMs,Bell());
        break;
    case Phase::Message:
        if (V.Pick==1) Tap(Out,53,.33,.22,557.);
        else
        {
            Tap(Out,77,.28,.14,982.);
            Rustle(Out,7745,759,.32,.79);
        }
        break;
    case Phase::Trap:
        Rustle(Out,37,689,.19,.56);
        Tap(Out,807,.44,.31,213.);
        Police(Out);
        break;
    case Phase::Raid:Entry(Out);break;
    case Phase::Review:
        if (V.T+1.e-6<Take::WashSeconds) AddAt(Out,0,Bell());
        break;
    default:break;
    }
    return Out;
}
}
