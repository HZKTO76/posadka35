// №62. Завтрак в «Севере». Стерео PCM16 48 кГц, без речи и музыки.
#pragma once
#include "PosadkaTourRun.h"
#include "PosadkaMarketSound.h"
#include "PosadkaWardSound.h"

namespace PosadkaTour::Foley
{
inline constexpr int BeatMs=int(Seconds*1000.+.5),StampMs=int(Take::Beat*1000.+.5);
inline constexpr int TouchMs=740,PressMs=int(Take::End*1000.+.5);
static_assert(BeatMs==2400 && PressMs==1400);
inline int SpanMs(const Take& V){return V.Now==Phase::Stamp ? PressMs:V.Parts()*BeatMs;}

namespace Detail
{
namespace Cafe=PosadkaCafe::WindowSound;
using Cafe::Air;
using Cafe::Add;
using Cafe::Ms;
using Cafe::Noise;
using Cafe::Pcm;
using Cafe::Rate;
using Cafe::Soft;
using Cafe::Tau;
using PosadkaWard::Corridor::Fabric;
using PosadkaMarket::Foley::Detail::Tap;
inline constexpr double PhoneSide=-.10,TicketSide=.63;

// Ложка касается кромки и отскакивает. У дальней посуды другое
// соотношение резонансов. Подмешиваем отражение от окна.
inline void Saucer(Pcm& Out,int At,double Side,double Gain,bool Full)
{
    std::array<float,234*Ms> Wave{};
    using PosadkaEncore::Detail::Strike;
    for (int N:{0,47*Ms})
    {
        const double K=N==0 ? 1.:.41;
        Strike(Wave,N,Full ? 1246.:1550.,.037,K*2350.);
        Strike(Wave,N,Full ? 3048.:3392.,.029,K*3140.);
        Strike(Wave,N,5013.,.012,K*1530.);
    }
    Cafe::Place(Out,At,234,Side,[&](int I){return Gain*Wave[I];});
    Cafe::Place(Out,At+32,234,-Side,[&](int I){return Gain*.16*Wave[I];});
}

// У окна слышна улица, из кухни — вентиляция и отдельные
// касания тарелок. Для низкого фона достаточно 8 кГц.
inline Pcm Room(const Take& V)
{
    const int Frames=SpanMs(V)*Ms,Seed=17381*int(V.Now);
    Pcm Out(2*Frames);
    Air Window,Kitchen;
    double A=0.,B=0.;
    for (int N=0;N<Frames-8*Ms;N+=6)
    {
        const double Envelope=Soft(N,56*Ms)*Soft(Frames-8*Ms-N,168*Ms);
        const double Road=Window.Band(Noise(N+Seed),.014,.143);
        const double Vent=Kitchen.Band(Noise(N+Seed+68331),.077,.72);
        const double Left=Envelope*(595.*Road+387.*Vent+74.*std::sin(Tau*99.6*N/Rate));
        const double Right=Envelope*(1305.*Road+181.*Vent);
        for (int I=0;I<6;++I)
        {
            Out[2*(N+I)]=Add(0,A+(Left-A)*I/6.);
            Out[2*(N+I)+1]=Add(0,B+(Right-B)*I/6.);
        }
        A=Left;B=Right;
    }
    if (V.Parts()>1)
    {
        const int At=BeatMs+180+Seed%1019;
        Saucer(Out,At,-.88,.182,false);
        if (V.Parts()==3) Saucer(Out,At+486,-.75,.112,true);
    }
    return Out;
}

// Кипяток в стакан. Столб воздуха укорачивается, на конце струи две капли.
inline void Tea(Pcm& Out)
{
    Cafe::Place(Out,52,1030,-.35,[Jet=Air{},Lip=0.](int N) mutable
    {
        const double Flow=Soft(N,111*Ms)*Soft(1030*Ms-N,251*Ms);
        const double Water=Jet.Band(Noise(N+8613),.15,.64);
        Lip+=Tau*(581.+465.*Soft(N,907*Ms)+211.*Water)/Rate;
        return Flow*(2460.*Water+498.*std::sin(Lip));
    });
    for (int At:{1110,1196})
        Cafe::Place(Out,At,56,-.35,[=](int I)
        {
            const double T=double(I)/Rate;
            return 2410.*std::sin(Tau*T*((At==1110 ? 903.:1356.)+14700.*T))*std::exp(-T/.011);
        });
    Saucer(Out,1460,-.36,.77,true);
}

// Плотный лист афиши распрямляется. Палец идёт по ведомости
// дольше и без щелчка в конце строки.
inline void Leaf(Pcm& Out,int At,int Span,double Side,bool PosterSheet)
{
    Cafe::Place(Out,At,Span,Side,[=,Bend=Air{},Page=Air{}](int N) mutable
    {
        const double Grain=Noise(N+At*493);
        const double Edge=std::abs(Bend.Band(Grain,.001,.013));
        const double Snap=PosterSheet ? 3810.*Soft(13*Ms-std::abs(N-Span*34),13*Ms):0.;
        const double Rub=Page.Band(Grain,PosterSheet ? .13:.26,.87);
        return Soft(N,31*Ms)*Soft(Span*Ms-N,139*Ms)*(1330.+14500.*Edge+Snap)*Rub;
    });
}

// Сухой корешок пружинит у края штампа. Если номер смазали,
// вместо короткого отлипания слышен длинный шорох под подушкой.
inline void Stub(Pcm& Out,bool Legible)
{
    Leaf(Out,74,Legible ? 349:621,TicketSide,Legible);
    if (Legible)
    {
        for (int At:{92,119,143})
            Cafe::Place(Out,At,21,TicketSide,[At,Rip=Air{}](int N) mutable
            {
                return 5150.*Rip.Band(Noise(N+2781*At),.25,.91)*std::exp(-N/284.);
            });
    }
}

// Динамик телефона на столе. Гудок обрывается при ответе Вики.
inline void Call(Pcm& Out,int At)
{
    Cafe::Place(Out,At,566,PhoneSide,[](int N)
    {
        const double X=Tau*425.*N/Rate;
        return Soft(N,9*Ms)*Soft(566*Ms-N,23*Ms)*(2110.*std::sin(X)+201.*std::sin(2.*X));
    });
    Tap(Out,At+580,PhoneSide,.18,763.);
}

// Сжимаем пружину до касания бумаги. Удар совпадает с центром
// игрового окна. Слабый отскок защёлки уже за первым импульсом.
inline void Press(Pcm& Out)
{
    static_assert(StampMs>=211 && StampMs+404<PressMs);
    Cafe::Place(Out,StampMs-211,211,TicketSide,[](int N)
    {
        const double T=double(N)/Rate;
        return Soft(N,95*Ms)*(780.*std::sin(Tau*T*(294.+713.*T))+532.*Noise(N+13711));
    });
    Tap(Out,StampMs,TicketSide,.95,179.);
    Tap(Out,StampMs+51,-TicketSide,.19,359.);
    Tap(Out,StampMs+151,TicketSide,.24,676.,true);
}
}

inline std::vector<int16_t> Sound(const Take& V)
{
    using namespace Detail;
    if (!SpanMs(V)) return {};
    auto Out=Room(V);
    switch (V.Now)
    {
    case Phase::Entry:
        Tea(Out);
        Fabric(Out,BeatMs+429,734,.46,2630.);
        break;
    case Phase::Poster:
        Tap(Out,TouchMs,.35,.38,216.);
        Leaf(Out,TouchMs+34,391,.35,true);
        break;
    case Phase::Ledger:
        Tap(Out,TouchMs,.09,.29,184.);
        Leaf(Out,TouchMs+63,846,.09,false);
        break;
    case Phase::Phone:
        Tap(Out,TouchMs,PhoneSide,.36,662.);
        Tap(Out,TouchMs+396,PhoneSide,.22,731.);
        break;
    case Phase::Wrong:
        Fabric(Out,110,372,-.61,2740.);
        Leaf(Out,524,415,.1,false);
        break;
    case Phase::Reveal:
        Tap(Out,TouchMs,PhoneSide,.26,512.);
        Call(Out,TouchMs+149);
        break;
    case Phase::Warn:
        Leaf(Out,380,782,.23,true);
        Fabric(Out,BeatMs+75,631,.51,3420.);
        break;
    case Phase::Quiet:
        Tap(Out,TouchMs,PhoneSide,.24,746.);
        Fabric(Out,478,744,-.47,3850.);
        break;
    case Phase::Joint:
        Leaf(Out,461,740,.17,false);
        Tap(Out,BeatMs+355,PhoneSide,.37,729.);
        break;
    case Phase::Stamp:Press(Out);break;
    case Phase::Torn:case Phase::Lost:Stub(Out,V.Slip==1);break;
    case Phase::Review:
        if (V.Slip==1) Leaf(Out,189,477,TicketSide,false);
        Fabric(Out,634,821,-.56,3470.);
        if (V.Pick==3 && V.Knock)
        {
            // В отеле друзья договорились записать два удара для трека.
            Tap(Out,BeatMs,-.59,.39,208.);
            Tap(Out,BeatMs+800,-.59,.32,208.);
        }
        break;
    default:break;
    }
    return Out;
}
}
