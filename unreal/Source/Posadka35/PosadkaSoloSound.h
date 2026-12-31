// №63. Сцена у ДК. Стерео PCM16 LR, 48 кГц. Мастер игрока нужен только в Live.
#pragma once
#include "PosadkaSoloRun.h"
#include "PosadkaOpenAirSound.h"

namespace PosadkaSolo::Foley
{
inline constexpr int BeatMs=int(Seconds*1000.+.5),LiveMs=int(Take::LiveDuration*1000.+.5);
inline constexpr int SignalMs(int I){return I<0 || I>=3 ? -1:int(Take::Beat(I)*1000.+.5);}
inline int SpanMs(const Take& V){return V.Now==Phase::Live ? LiveMs:V.Parts()*BeatMs;}
static_assert(BeatMs==2400 && LiveMs==3*BeatMs);

namespace Detail
{
namespace Stage=PosadkaOpenAir::Foley::Detail;
using Stage::Pcm;
using Stage::Ms;
using Stage::MixPcm;
using Stage::Soft;
using Stage::Microphone;
using Stage::Shoes;
using Stage::Tap;
using Stage::Rustle;
using Stage::Hands;
using Stage::Clap;

inline Pcm Audience(const Take& V)
{
    // Шум уличной площадки из №48. На промахе ряды затихают.
    using Outside=PosadkaOpenAir::Phase;
    const auto Sound=V.Now==Phase::Entry ? Outside::Entrance:V.Now==Phase::Till ? Outside::Check:
        V.Now==Phase::Count ? Outside::Answer:V.Now==Phase::Miss ? Outside::Miss:
        V.Now==Phase::Verse ? Outside::Play:V.Now==Phase::Call ? Outside::Drop:Outside::Offer;
    return Stage::Rows(Sound,SpanMs(V));
}

// Экран телефона на стойке меняется при касании. Касса отзывается
// из толпы. У бесплатного входа и у возврата разные реакции зала.
inline void Counter(Pcm& Out,int Pick)
{
    Tap(Out,860,-.48,.49,592.);
    if (Pick==1)
    {
        Rustle(Out,1317,344,.58,.74);
        Tap(Out,1732,.56,.36,182.);
    }
    else
    {
        if (Pick==3) Rustle(Out,262,516,-.33,.84);
        Hands(Out,1456,Pick==3 ? 29:14,29);
        if (Pick==3) Hands(Out,3521,23,32);
    }
}

// Отсчёт идёт со стороны Утюга. Если в гостинице друзья стучали
// в стену, первые два хлопка заменяет тот же жест по стойке.
inline void CountIn(Pcm& Out,bool Knock)
{
    for (int I=0;I<7;++I)
    {
        const int At=SignalMs(0)+I*BeatMs/4;
        if (Knock && I<2) Tap(Out,At,.49,I ? .41:.53,208.);
        else Clap(Out,At,.49,6230.+I*445.,27031+1783*I,true);
    }
}

// При неизменной скорости r02 на трёх подъёмах записи слышен хлопок
// с ближнего края сцены. Громкость фонограммы убираем только под жест.
// Ни повтор, ни помощь Утюга не сдвигают сетку.
inline void Concert(Pcm& Out,const PosadkaSound::Master* Master)
{
    if (Master && Master->Ready())
    {
        constexpr double Start=8.41;
        constexpr int Frames=LiveMs*Ms;
        static_assert(Start+Take::LiveDuration<=16.);
        Pcm Music(Frames*2);
        Master->OnTheBet(Music.data(),Frames,Start);
        for (int N=0;N<Frames;++N)
        {
            const int Delta=N-SignalMs(N/(BeatMs*Ms))*Ms;
            const double Dip=Soft(Delta+102*Ms,78*Ms)*Soft(179*Ms-Delta,126*Ms);
            const double Gain=.83*Soft(N-8*Ms,58*Ms)*Soft(Frames-8*Ms-N,174*Ms)*(1.-.75*Dip);
            for (int Ch:{0,1}) Out[2*N+Ch]=MixPcm(Out[2*N+Ch],Gain*Music[2*N+Ch]);
        }
    }
    for (int I=0;I<3;++I)
    {
        const int At=SignalMs(I);
        // Средняя метка справа, у микрофона Утюга. Решение, отдавать
        // ли куплет, слышно уже в следующей сцене.
        Clap(Out,At,I==1 ? .57:-.57,18500.,57713+3911*I,true);
        Hands(Out,At+209,10+4*I,17);
    }
}

inline void Verse(Pcm& Out,bool Shared)
{
    Microphone(Out,110,-.42);
    if (Shared) Microphone(Out,BeatMs+132,.47);
    else Shoes(Out,BeatMs+165,.64,.52);
    Hands(Out,2*BeatMs+311,15,32);
    if (Shared)
    {
        Clap(Out,3*BeatMs+304,.45,7710.,23473,true);
        Hands(Out,3*BeatMs+982,47,26);
    }
    else
    {
        // Царёв пропускает строку. В паузе оседает и шум зала.
        for (int N=(3*BeatMs+1360)*Ms;N<int(Out.size()/2);++N)
        {
            const double Gain=.16+.84*Soft((3*BeatMs+1850)*Ms-N,490*Ms);
            for (int Ch:{0,1}) Out[2*N+Ch]=MixPcm(0,Gain*Out[2*N+Ch]);
        }
    }
}
}

inline std::vector<int16_t> Sound(const Take& V,const PosadkaSound::Master* Master=nullptr)
{
    using namespace Detail;
    if (!SpanMs(V)) return {};
    auto Out=Audience(V);
    switch (V.Now)
    {
    case Phase::Entry:
        Shoes(Out,138,-.68,.79);
        Shoes(Out,659,-.44,.93);
        Hands(Out,1152,19,36);
        if (V.Stub) Rustle(Out,BeatMs+208,594,.34,.92);
        Microphone(Out,2*BeatMs+1360,-.45);
        break;
    case Phase::Till:Counter(Out,V.Pick);break;
    case Phase::Count:CountIn(Out,V.Knock);break;
    case Phase::Live:Concert(Out,Master);break;
    case Phase::Miss:
        Tap(Out,93,V.Hits==1 ? .46:-.46,.38,509.,true);
        Shoes(Out,644,.64,.64);
        break;
    case Phase::Verse:Verse(Out,V.Shared);break;
    case Phase::Call:
        if (V.Shared) Hands(Out,78,23,37);
        Rustle(Out,1263,411,-.45,.83);
        Tap(Out,1710,-.45,.29,454.);
        Tap(Out,2002,-.45,.27,672.);
        break;
    default:break;
    }
    return Out;
}
}
