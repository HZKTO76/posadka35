// №83 «Чужая бронза». Фойе Дома судоходства, стерео PCM16 LE 48 кГц.
// Отдельная дорожка движения диска оставляет слышными дверь и шаги.
#pragma once
#include "PosadkaWharfRun.h"
#include "PosadkaOpenAirSound.h"

namespace PosadkaWharf::Foley
{
inline constexpr int BeatMs=int(Seconds*1000.+.5),ListenMs=int(ListenSeconds*1000.+.5);
inline constexpr int RailStart=250,RailStop=2700,SlideMs=410;
static_assert(BeatMs==3000 && ListenMs==5400 && Take::Last*1000.+SlideMs<ListenMs);
inline int SpanMs(const Take& V)
{
    if (V.Now==Phase::Listen) return ListenMs;
    return V.Waiting() ? Take::WashSeconds*1000:V.Parts()*BeatMs;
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
using Cafe::Place;
using PosadkaOpenAir::Foley::Detail::MixPcm;
using PosadkaOpenAir::Foley::Detail::Tap;
using PosadkaOpenAir::Foley::Detail::Rustle;

// Через левую фрамугу доносится гул с улицы. Светильник в коридоре
// дребезжит на частоте сети, когда раздвигаются двери.
inline Pcm Room(int Span,int Cycle,bool Open)
{
    Pcm Out(96*Span);
    const int Seed=(Cycle%4096)*17977;
    for (int Ch:{0,1})
    {
        Air Draft,Lamp,Fan;
        double Prev=0.;
        for (int N=5*Ms;N<(Span-5)*Ms;N+=6)
        {
            const double Road=Draft.Band(Noise(N+Seed+Ch*17931),.0014,.088);
            const double Duct=Fan.Band(Noise(N-Seed+Ch*7239),.009,.27);
            const double Buzz=Lamp.Band(Noise(Seed-N-139),.18,.78);
            const double Wave=std::sin(Tau*100.*N/Rate+.6*Ch);
            const double Power=Open && Ch ? 1.22:.61;
            const double Gate=Soft(N-5*Ms,48*Ms)*Soft((Span-5)*Ms-N,64*Ms);
            const double Next=Gate*((Ch ? 498.:961.)*Road+(Ch ? 540.:276.)*Duct+
                Power*(94.*Wave+232.*std::max(0.,Wave)*Buzz));
            for (int J=0;J<6;++J) Out[2*(N+J)+Ch]=MixPcm(0,Prev+(Next-Prev)*J/6.);
            Prev=Next;
        }
    }
    return Out;
}

// Тяжёлое основание касается стойки сначала краем, затем ложится плашмя.
// Высокие резонансы гаснут раньше низких. Сукно глушит второй контакт.
inline void Bronze(Pcm& Out,int At,double Level)
{
    Tap(Out,At,.13,Level*.58,89.);
    Place(Out,At+6,710,.13,[=,Wood=Air{}](int N) mutable
    {
        const double T=double(N)/Rate;
        return Level*(2060.*std::sin(Tau*345.*T)*std::exp(-T*8.5)+
            1750.*std::sin(Tau*989.*T)*std::exp(-T*19.)+
            1240.*std::sin(Tau*2143.*T)*std::exp(-T*38.)+
            4480.*Wood.Band(Noise(N+1111),.04,.59)*std::exp(-T*43.));
    });
    Tap(Out,At+47,.23,Level*.29,113.);
}

inline void Sole(Pcm& Out,int At,double Side,double Gain)
{
    Tap(Out,At,Side,Gain*.54,107.);
    Tap(Out,At+27,-.7*Side,Gain*.097,109.);
    Rustle(Out,At+52,193,Side,Gain*.63);
    Tap(Out,At+118,Side,Gain*.17,142.);
}

// Сначала освобождается фиксатор. Пара роликов разгоняется и проходит
// стык рельса по очереди. В конце хода створка садится в резиновый упор.
inline void Rail(Pcm& Out)
{
    Tap(Out,RailStart,.4,.46,638.,true);
    constexpr int Span=RailStop-RailStart;
    Place(Out,RailStart,Span,.55,[Bearing=Air{},PhaseRad=0.,Travel=0.](int N) mutable
    {
        const double Speed=Soft(N,472*Ms)*Soft(Span*Ms-N,385*Ms);
        Travel+=Speed*Tau*12./Rate;
        PhaseRad+=Tau*(189.+473.*Speed+22.*std::sin(Travel*.31))/Rate;
        const double Drag=1760.*Bearing.Band(Noise(N+771),.015,.31);
        const double Squeal=Soft(N-799*Ms,234*Ms)*Soft(1472*Ms-N,282*Ms);
        return Speed*(Drag*(1.+.37*std::sin(Travel))+510.*std::sin(Travel*7.2)+
            1020.*Squeal*std::sin(PhaseRad));
    });
    Tap(Out,1046,.52,.17,296.,true);
    Tap(Out,1694,.63,.21,296.,true);
    Tap(Out,RailStop,.77,.52,93.);
    Tap(Out,RailStop+64,-.36,.09,97.);
}

inline void Reveal(Pcm& Out)
{
    Rail(Out);
    Sole(Out,1924,.73,.52);
    Sole(Out,2531,.63,.74);
    Sole(Out,3265,.56,.93);
    Sole(Out,3970,.47,.79);
    Rustle(Out,4310,614,.43,.62);
}
}

// Палец чуть прижимает край диска к сукну. Сначала слышно, как срывается
// трение покоя, затем ворс шуршит слабее под движущимся диском.
inline Detail::Pcm Click()
{
    using namespace Detail;
    Pcm Out(SlideMs*96);
    Place(Out,7,365,.14,[Felt=Air{},Nail=Air{},Drag=0.](int N) mutable
    {
        const double Speed=Soft(N,47*Ms)*Soft(365*Ms-N,202*Ms);
        Drag+=Tau*(100.+378.*Speed)/Rate;
        const double Grain=Felt.Band(Noise(7987+N),.089,.76);
        const double Edge=Nail.Band(Noise(9366-N),.02,.23);
        return Speed*((1.+.31*std::sin(Drag))*2730.*Grain+7190.*Edge*std::exp(-N/2601.));
    });
    Rustle(Out,116,276,.33,.43);
    return Out;
}

inline Detail::Pcm Sound(const Take& V)
{
    const int Span=SpanMs(V);
    if (!Span) return {};
    auto Out=Detail::Room(Span,17*int(V.Now)+V.WashCycle(),V.Now==Phase::After || V.Ready());
    using Detail::Rustle;
    using Detail::Tap;
    switch (V.Now)
    {
    case Phase::Entry:
        Rustle(Out,388,561,-.34,.73);
        Tap(Out,1103,.17,.39,155.);
        Detail::Bronze(Out,2406,.71);
        Rustle(Out,5814,278,.06,.32);
        break;
    case Phase::Choice:case Phase::Review:
        Rustle(Out,1410+(V.WashCycle()%7)*277,537,-.42,.44);
        break;
    case Phase::Source:
        if (V.Pick==1) Detail::Bronze(Out,572,.43);
        if (V.Pick==2)
        {
            // Едва слышный скрип башмака выдаёт Гошу перед репликой Утюга.
            Detail::Sole(Out,5513,.64,.29);
            Tap(Out,5687,.61,.12,748.,true);
        }
        if (V.Pick==3)
        {
            Rustle(Out,447,668,-.42,.73);
            Tap(Out,2790,-.12,.21,166.);
            Detail::Bronze(Out,5203,.27);
        }
        break;
    case Phase::Listen:Detail::Reveal(Out);break;
    case Phase::After:
        Rustle(Out,363,459,V.Passed ? -.4:.4,.55);
        Detail::Sole(Out,2790,.45,.44);
        Detail::Bronze(Out,8660,.45);
        break;
    default:break;
    }
    return Out;
}
}
