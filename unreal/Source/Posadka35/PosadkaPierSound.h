// №75. Затон после падения самолёта. Стерео PCM16 LR 48 кГц, без музыки.
#pragma once
#include "PosadkaPierRun.h"
#include "PosadkaOpenAirSound.h"

namespace PosadkaPier::Foley
{
inline constexpr int BeatMs=int(Seconds*1000.+.5),ThrowMs=690,SplashMs=620;
static_assert(BeatMs==2600);
inline int SpanMs(const Take& V){return V.Waiting() ? Take::WashSeconds*1000:V.Parts()*BeatMs;}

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

// На дальнем берегу тихо. Ближе к левому борту вода бьётся в сваи.
// Отдельные гребни в каналах, оба уха слышат один и тот же накат.
inline Pcm Inlet(const Take& V,int Span)
{
    Pcm Out(2*Ms*Span);
    constexpr int Step=4;
    for (int Side:{-1,1})
    {
        Air Water,Foam,Reeds,Swell;
        const int Seed=27077*Side+int(V.Now)*6007+379*(V.WashCycle()%97);
        double Previous=0.;
        for (int I=5*Ms;I<(Span-5)*Ms;I+=Step)
        {
            const double Crest=Swell.Band(Noise(Seed+I),.00009,.00058);
            const double Lace=Foam.Band(Noise(Seed-I),.074,.63);
            const double Wash=Water.Band(Noise(Seed+29413-I),.004,.106);
            const double Wind=Reeds.Band(Noise(Seed-11631+I),.0009,.021);
            const double Surf=(460.+24000.*std::abs(Crest))*(.44*Lace+Wash);
            const double Next=Soft(I-5*Ms,103*Ms)*Soft((Span-5)*Ms-I,145*Ms)*(Surf+970.*Wind);
            const int Ch=Side>0;
            for (int J=0;J<Step;++J)
            {
                const double Y=Previous+(Next-Previous)*J/Step;
                const int Ear=2*(I+J)+Ch;
                Out[Ear]=MixPcm(Out[Ear],Y);
                Out[Ear^1]=MixPcm(Out[Ear^1],.33*Y);
            }
            Previous=Next;
        }
    }
    return Out;
}

// При ударе вода расходится по сторонам, затем слышны отдельные капли.
inline void Slap(Pcm& Out,int At,double Pan,double Gain)
{
    Cafe::Place(Out,At,494,Pan,[=,Body=Air{},Spray=Air{}](int N) mutable
    {
        const double T=double(N)/Rate;
        const double A=Body.Band(Noise(At*63+N),.006,.066);
        const double B=Spray.Band(Noise(At*71-N),.053,.66);
        return Gain*(19740.*A*std::exp(-T/.076)+5420.*B*Soft(N,13*Ms)*std::exp(-T/.147));
    });
    for (int I=0;I<12;++I)
    {
        const int Delay=115+I*33+int(15.*Noise(At+I));
        const double Side=Pan*.79+.2*Noise(At-I);
        const double Freq=1081.+656.*Noise(At-I*37);
        Cafe::Place(Out,At+Delay,64,Side,[=](int N)
        {
            const double T=double(N)/Rate;
            const double Ping=std::sin(Tau*T*Freq*(1.+T*9.6));
            return Gain*(1350.*Ping+935.*Noise(N-At))*std::exp(-T/.0081);
        });
    }
}

// Скрип уключины при перекладке весла. Сухое трение срывается у упора.
inline void Rowlock(Pcm& Out,int At)
{
    Cafe::Place(Out,At,421,.54,[Angle=0.,Grain=Air{}](int N) mutable
    {
        const double T=double(N)/Rate;
        const double Drag=Grain.Band(Noise(N-21737),.001,.05);
        Angle+=Tau*(410.+970.*T-1980.*T*T+86.*Drag)/Rate;
        return Soft(N,45*Ms)*Soft(421*Ms-N,143*Ms)*
            ((720.+1560.*Drag)*std::sin(Angle)+363.*std::sin(Angle*2.96)+3820.*Drag);
    });
    Tap(Out,At+357,.52,.41,267.,true);
}
}

// Старт по нажатию. Короткие удары петель линя о край доски редеют,
// пока круг уходит от руки. Всплеск вызывается только при приводнении.
inline std::vector<int16_t> Throw()
{
    Detail::Pcm Out(96*ThrowMs);
    Detail::Rustle(Out,3,365,-.68,1.14);
    for (int I=0;I<5;++I)
        Detail::Tap(Out,55+I*(46+I*10),-.54+.14*I,.34-.049*I,189.+I*12.);
    return Out;
}
inline std::vector<int16_t> Splash()
{
    Detail::Pcm Out(96*SplashMs);
    Detail::Slap(Out,4,.28,.34);
    return Out;
}

inline std::vector<int16_t> Sound(const Take& V)
{
    const int Span=SpanMs(V);
    if (!Span) return {};
    auto Out=Detail::Inlet(V,Span);
    switch (V.Now)
    {
    case Phase::Cast:case Phase::Boat:case Phase::Review:
        Detail::Slap(Out,978,-.46,.14);
        Detail::Slap(Out,4310,.51,.1);
        break;
    case Phase::Entry:
        Detail::Tap(Out,165,-.64,.4,104.);
        Detail::Tap(Out,457,-.52,.52,123.);
        Detail::Slap(Out,BeatMs+861,.33,V.Hurt ? .36:.65);
        break;
    case Phase::Grip:
        Detail::Rustle(Out,820,617,.32,.48);
        Detail::Slap(Out,1571,.45,.31);
        break;
    case Phase::Pull:
        if (V.Pick==2)
        {
            Detail::Rustle(Out,85,1367,-.48,.89);
            Detail::Tap(Out,V.UnderDeck ? 457:860,-.47,.46,328.,true);
        }
        else Detail::Tap(Out,811,-.34,.53,122.);
        Detail::Slap(Out,BeatMs+113,-.76,.89);
        Detail::Rowlock(Out,BeatMs+775);
        Detail::Slap(Out,BeatMs+1309,.67,.78);
        Detail::Tap(Out,BeatMs+2032,.64,.59,102.);
        Detail::Rustle(Out,2*BeatMs+381,946,.24,.66);
        break;
    case Phase::After:
        Detail::Rustle(Out,139,589,-.16,.34);
        if (V.Mechanic) Detail::Tap(Out,677,-.33,.21,324.);
        break;
    default:break;
    }
    return Out;
}
}
