// №77. Коридор «Севера», шаги по дорожке, замок, разговор за дверью.
// Стерео PCM16 LR, 48 кГц. Технические звуки телефона создаются в игре.
#pragma once
#include "PosadkaLotRun.h"
#include "PosadkaOpenAirSound.h"

namespace PosadkaLot::Foley
{
inline constexpr int BeatMs=int(Seconds*1000.+.5),LoopMs=Take::WashSeconds*1000,BuzzMs=int(Take::FirstBuzz*1000.+.5);
inline constexpr int BuzzEndMs=int(Take::LastBuzz*1000.+.5);
static_assert(BeatMs==2800 && BuzzMs==1000 && BuzzEndMs==1700);
inline int SpanMs(const Take& V)
{
    return V.Waiting() ? LoopMs:V.Parts()*BeatMs;
}

namespace Detail
{
namespace Cafe=PosadkaCafe::WindowSound;
using Cafe::Air;
using Cafe::Pcm;
using Cafe::Ms;
using Cafe::Rate;
using Cafe::Noise;
using Cafe::Soft;
using Cafe::Tau;
using PosadkaOpenAir::Foley::Detail::MixPcm;
using PosadkaOpenAir::Foley::Detail::Tap;
using PosadkaOpenAir::Foley::Detail::Rustle;

// Из-под двери справа слышна вытяжка. За стеной с другой стороны
// тянется едва слышный шум улицы.
inline Pcm Hall(int Span,int Cycle)
{
    Pcm Out(2*Ms*Span);
    const int Seed=(Cycle%4096)*8129;
    for (int Ch:{0,1})
    {
        Air Fan,Street,Ripple;
        double Prev=0.;
        for (int N=4*Ms;N<(Span-4)*Ms;N+=4)
        {
            const double Draft=Fan.Band(Noise(41759*Ch+N+Seed),.006,.136);
            const double Cars=Street.Band(Noise(8127*Ch-N-Seed),.00028,.019);
            const double Swell=Ripple.Band(Noise(N+Seed+17141),.00016,.0011);
            const double Room=Ch ? 670.*Draft+620.*Cars:422.*Draft+(1380.+8370.*std::abs(Swell))*Cars;
            const double Next=Soft(N-4*Ms,23*Ms)*Soft((Span-4)*Ms-N,35*Ms)*Room;
            for (int J=0;J<4;++J)
                Out[2*(N+J)+Ch]=MixPcm(0,Prev+(Next-Prev)*J/4.);
            Prev=Next;
        }
    }
    return Out;
}

// Резина по ковролину. Пятка, перекат и отражение с дальней стены.
inline void Step(Pcm& Out,int At,double Pan,double Level)
{
    Tap(Out,At,Pan,Level*.32,87.);
    Rustle(Out,At+43,211,Pan,Level*.57);
    Tap(Out,At+37,-.8*Pan,Level*.09,109.);
}

// Вибромотор телефона разгоняется с дребезгом чехла. Игровой компонент
// глушит его в момент успешного ввода, не перезапуская очередь.
inline void Vibrator(Pcm& Out,int At,int Span)
{
    Cafe::Place(Out,At,Span,-.31,[=,PhaseRad=0.,Shell=Air{}](int N) mutable
    {
        const double Spin=Soft(N,28*Ms)*Soft(Span*Ms-N,85*Ms);
        PhaseRad+=Tau*(109.+66.*Spin)/Rate;
        const double Rattle=Shell.Band(Noise(N+At),.042,.54);
        return Spin*(2690.*std::sin(PhaseRad)+1370.*std::sin(2.*PhaseRad)+2060.*Rattle);
    });
}

// Короткий сигнал занятой линии, без музыки и голоса автоответчика.
inline void Busy(Pcm& Out)
{
    // Обрыв и гудки приходятся на четвёртое окно длинного плана.
    // Локальный буфер не ограничен десятью секундами окна кофейни.
    for (int I=0;I<4;++I)
    {
        const int Base=(3*BeatMs+154+I*630)*Ms;
        for (int N=0;N<324*Ms;++N)
        {
            const double Tone=2370.*Soft(N,6*Ms)*Soft(324*Ms-N,7*Ms)*std::sin(Tau*425.*N/Rate);
            const int K=2*(Base+N);
            Out[K]=MixPcm(Out[K],Tone);
            Out[K+1]=MixPcm(Out[K+1],Tone*.83);
        }
    }
}
}

// На записи, которую заберёт Рома, слышны два удара ключа о плитку
// и дребезг кольца. Сохраняем интервал и тембр для сверки в №82.
inline constexpr int KeyMs=116,ReboundMs=173;
inline void Key(Detail::Pcm& Out,int At)
{
    if (At<0 || size_t(At)>=Out.size()/96) return;
    static const auto Clip=[]
    {
        Detail::Pcm Wave(96*512);
        Detail::Tap(Wave,0,.64,.67,1287.,true);
        Detail::Tap(Wave,11,.64,.19,2689.,true);
        Detail::Tap(Wave,ReboundMs,.69,.43,1287.,true);
        Detail::Tap(Wave,ReboundMs+28,.7,.23,2689.,true);
        Detail::Tap(Wave,ReboundMs+69,.7,.12,1646.,true);
        return Wave;
    }();
    const auto Offset=size_t(At)*96,Count=std::min(Clip.size(),Out.size()-Offset);
    for (size_t I=0;I<Count;++I) Out[Offset+I]=Detail::MixPcm(Out[Offset+I],Clip[I]);
}

inline std::vector<int16_t> Sound(const Take& V)
{
    const int Span=SpanMs(V);
    if (!Span) return {};
    auto Out=Detail::Hall(Span,V.WashCycle());
    switch (V.Now)
    {
    case Phase::Entry:
        Detail::Step(Out,99,-.56,.84);
        Detail::Step(Out,544,-.28,.62);
        Detail::Rustle(Out,BeatMs+437,481,.21,.49);
        Detail::Tap(Out,2*BeatMs+188,.61,.29,177.);
        break;
    case Phase::Buzz:
        Detail::Vibrator(Out,BuzzMs,BuzzEndMs-BuzzMs);
        break;
    case Phase::Reveal:
        if (V.Muted) Detail::Rustle(Out,154,214,-.45,.41);
        else
        {
            Detail::Step(Out,438,.91,.54);
            Detail::Step(Out,892,.75,.86);
            Detail::Tap(Out,2*BeatMs+137,.73,.74,291.,true);
            Detail::Tap(Out,2*BeatMs+221,.76,.31,164.);
        }
        break;
    case Phase::After:
        if (V.Pick==1)
        {
            Detail::Tap(Out,72,-.38,.18,366.);
            Detail::Tap(Out,3*BeatMs+46,-.35,.54,678.,true);
            Detail::Rustle(Out,3*BeatMs+338,388,-.27,.48);
        }
        else
        {
            if (V.Muted)
            {
                Key(Out,KeyMs);
                Detail::Tap(Out,BeatMs+551,.27,.27,232.);
            }
            else
            {
                Detail::Step(Out,185,.46,.98);
                Detail::Step(Out,530,.68,.81);
                Detail::Step(Out,941,.89,.53);
                Detail::Tap(Out,1692,.92,.74,91.);
            }
            Detail::Rustle(Out,2*BeatMs+417,611,-.39,.57);
            Detail::Busy(Out);
        }
        break;
    default:break;
    }
    return Out;
}
}
