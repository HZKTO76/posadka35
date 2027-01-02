// №76. Стерео PCM16 LR 48 кГц. Исходные дорожки показа содержат только
// неровный холостой ход и звон ключей. Музыки и заменителей голосов нет.
#pragma once
#include "PosadkaSilenceRun.h"
#include "PosadkaOpenAirSound.h"

namespace PosadkaSilence::Foley
{
inline constexpr int BeatMs=int(Seconds*1000.+.5),LoopMs=Take::WashSeconds*1000,UnplugMs=BeatMs+350,RejectMs=322;
inline constexpr int Knocks[]={425,825,Take::ThirdMs};
static_assert(BeatMs==2800);
inline int SpanMs(const Take& V)
{
    return V.Waiting() ? LoopMs:V.Parts()*BeatMs;
}
inline constexpr bool Keys(int Millis)
{
    for (int At:Knocks)
        if (Millis%LoopMs>=At && Millis%LoopMs<At+170) return true;
    return false;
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

// Общая подложка гаража остаётся и после отключения пульта.
// Низкий ветер у ворот и шорох кабеля не уходят в абсолютный ноль.
inline Pcm Room(int Span,double Level,int Cycle)
{
    Pcm Out(2*Ms*Span);
    const int Seed=(Cycle%4096)*9221;
    for (int Ch:{0,1})
    {
        Air Door,Wire;
        double Prev=0.;
        for (int I=4*Ms;I<(Span-4)*Ms;I+=4)
        {
            const double Wind=Door.Band(Noise(37019*Ch+I+Seed),.001,.037);
            const double Hiss=Wire.Band(Noise(5167*Ch-I-Seed),.046,.52);
            const double Next=Level*Soft(I-4*Ms,24*Ms)*Soft((Span-4)*Ms-I,32*Ms)*(1150.*Wind+164.*Hiss);
            for (int J=0;J<4;++J)
                Out[2*(I+J)+Ch]=MixPcm(0,Prev+(Next-Prev)*J/4.);
            Prev=Next;
        }
    }
    return Out;
}

// Четыре цилиндра, два рабочих хода за оборот. У каждой машины в ряду
// свои холостые обороты. После выключения зажигания обороты падают.
inline void Idle(Pcm& Out,int Start,int Stop,double Pan,double Rpm,double Level,int Decay)
{
    Air Pipe,Clatter;
    double Turn=0.,Prev=0.;
    for (int I=Start*Ms;I<Stop*Ms;I+=6)
    {
        const int Seed=int(Rpm)*953+I;
        const double Uneven=Pipe.Band(Noise(Seed),.0003,.006);
        const double Iron=Clatter.Band(Noise(8121-Seed),.019,.33);
        const double Run=Soft(Stop*Ms-I,Decay*Ms);
        Turn+=Tau*6.*(Rpm+74.*Uneven)*(.27+.73*Run)/(60.*Rate);
        const double Pulse=std::sin(2.*Turn);
        const double Exhaust=913.*Pulse+782.*std::sin(4.*Turn)+636.*std::sin(8.*Turn);
        const double Next=Level*Run*Soft(I-Start*Ms,25*Ms)*(Exhaust+(2160.+946.*Pulse)*Iron);
        for (int J=0;J<6;++J)
        {
            const double F=Prev+(Next-Prev)*J/6.;
            const int K=2*(I+J);
            Out[K]=MixPcm(Out[K],F*(1.-.56*std::max(0.,Pan)));
            Out[K+1]=MixPcm(Out[K+1],F*(1.+.56*std::min(0.,Pan)));
        }
        Prev=Next;
    }
}

// Связка касается пульта. У самого ключа и соседней шайбы
// разные резонансы, последние два удара тише первого.
inline void Keyring(Pcm& Out,int Start,double Pan,double Gain)
{
    for (int At:Knocks)
    {
        const double Weight=Gain*(At==Knocks[0] ? 1.:At==Knocks[1] ? .72:.87);
        Tap(Out,Start+At,Pan,.46*Weight,896.,true);
        Tap(Out,Start+At+17,Pan,.26*Weight,1891.,true);
        Tap(Out,Start+At+43,Pan,.11*Weight,1163.,true);
    }
}
}

inline std::vector<int16_t> Reject()
{
    Detail::Pcm Out(96*RejectMs);
    Detail::Rustle(Out,4,117,-.15,.37);
    Detail::Tap(Out,49,-.17,.41,134.);
    return Out;
}

inline std::vector<int16_t> Sound(const Take& V)
{
    const int Span=SpanMs(V);
    if (!Span) return {};
    auto Out=Detail::Room(Span,V.Now==Phase::Review ? .45:1.,V.WashCycle());
    switch (V.Now)
    {
    case Phase::Entry:
        Detail::Rustle(Out,94,V.Hurt ? 1110:539,.46,V.Hurt ? .58:.36);
        Detail::Tap(Out,V.Hurt ? 1052:482,.51,.25,V.Hurt ? 342.:130.);
        Detail::Idle(Out,BeatMs+195,Span-8,-.22,828.,.38,75);
        Detail::Keyring(Out,BeatMs,.12,.68);
        break;
    case Phase::Listen:
    {
        const double Side=V.Motor==1 ? -.76:.76;
        if (!V.Monitor || V.Monitor==V.Motor) Detail::Idle(Out,4,LoopMs-4,Side,828.,1.,38);
        if (!V.Monitor || V.Monitor!=V.Motor) Detail::Keyring(Out,0,-Side,1.);
        break;
    }
    case Phase::Quiet:
        Detail::Tap(Out,45,-.19,.33,167.);
        Detail::Keyring(Out,0,.1,.84);
        break;
    case Phase::After:
        if (V.Pick==2)
        {
            // Сначала палец тянет за гильзу, затем пружина отпускает штекер.
            Detail::Idle(Out,4,UnplugMs,.32,828.,.56,4);
            Detail::Rustle(Out,BeatMs+100,481,.58,.49);
            Detail::Tap(Out,UnplugMs,.62,.69,305.,true);
            Detail::Tap(Out,UnplugMs+84,.45,.27,108.);
        }
        else if (V.Pick==3 && !V.MixWithFather())
        {
            // Отцовская машина замолкает первой. Остальные стихнут следом.
            Detail::Idle(Out,4,3*BeatMs+357,-.51,793.,.57,329);
            Detail::Idle(Out,4,3*BeatMs+1132,.76,856.,.42,387);
            Detail::Idle(Out,4,3*BeatMs+1730,.15,912.,.24,444);
        }
        else Detail::Rustle(Out,313,721,.28,.46);
        break;
    default:break;
    }
    return Out;
}
}
