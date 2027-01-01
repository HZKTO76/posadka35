// №80. Старый кинозал. Стерео PCM16 LE 48 кГц, без музыкального мастера.
#pragma once
#include "PosadkaReelRun.h"
#include "PosadkaOpenAirSound.h"

namespace PosadkaReel::Foley
{
inline constexpr int BeatMs=int(Seconds*1000.+.5),LoopMs=Take::WashSeconds*1000;
inline constexpr int SearchMs=int(SearchSeconds*1000.+.5),FlashMs=int(FlashSeconds*1000.+.5);
inline constexpr int SeatMs=int(Take::FirstGap*1000.+.5),SeatEndMs=int(Take::LastGap*1000.+.5);
inline constexpr int StampMs=int(Take::FirstFlash*1000.+.5),StampEndMs=int(Take::LastFlash*1000.+.5);
inline constexpr int RelayMs=800;
inline constexpr int ClickMs=172;
inline int SpanMs(const Take& V)
{
    if (V.Now==Phase::Search) return SearchMs;
    if (V.Now==Phase::Flash) return FlashMs;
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
using Cafe::Place;
using PosadkaOpenAir::Foley::Detail::MixPcm;
using PosadkaOpenAir::Foley::Detail::Tap;
using PosadkaOpenAir::Foley::Detail::Rustle;
using PosadkaProof::Foley::Detail::Shoes;

// Проекционная кабина справа над задним рядом. Вентиляция непрерывна.
// Грейфер подаёт кадр каждые 2 000 отсчётов. Через стекло доходит
// короткий шорох перфорации, в левом ухе слышно отражение от стены.
inline Pcm Hall(int Span,int Seed)
{
    Pcm Out(2*Ms*Span);
    constexpr int Frame=Cafe::Rate/24;
    for (int Ch:{0,1})
    {
        Air Fan,Duct,Film;
        double Prev=0.;
        for (int N=4*Ms;N<(Span-4)*Ms;N+=4)
        {
            const int Local=N+(Ch ? 0:-11*Ms)+Frame;
            const int Pull=Local%Frame;
            const double Lift=Soft(Pull,27)*Soft(419-Pull,389);
            const double Flutter=Film.Band(Noise(Local+Seed),.08,Ch ? .77:.46);
            const double Motor=Fan.Band(Noise(N-Seed),.021,.14);
            const double Vent=Duct.Band(Noise(N+Seed-79019+Ch*9273),.002,.044);
            const double Gate=Soft(N-4*Ms,43*Ms)*Soft((Span-4)*Ms-N,48*Ms);
            const double Change=1.+.13*Noise(Seed+Local/Frame);
            const double Next=Gate*(739.*Vent+(Ch ? 1.:.57)*(597.*Motor+1160.*Change*Lift*Flutter));
            for (int I=0;I<4;++I)
                Out[2*(N+I)+Ch]=MixPcm(0,Prev+(Next-Prev)*I/4.);
            Prev=Next;
        }
    }
    return Out;
}

// Защёлка откидного сиденья. После щелчка пружина трётся о втулку,
// а у дальнего упора фанера ударяется о резиновую прокладку.
inline void Hinge(Pcm& Out)
{
    Tap(Out,SeatMs,.35,.62,301.,true);
    Tap(Out,SeatMs+19,.38,.29,133.);
    constexpr int Span=SeatEndMs-SeatMs;
    Place(Out,SeatMs,Span,.35,[Pin=Air{},Slip=Air{}](int N) mutable
    {
        const double Friction=Pin.Band(Noise(N+36721),.022,.25);
        const double Drag=Slip.Band(Noise(3731-N),.00021,.0023);
        return Soft(N,33*Ms)*Soft(Span*Ms-N,189*Ms)*Friction*(1035.+68700.*std::abs(Drag));
    });
    Tap(Out,SeatEndMs,.28,.52,99.);
}

// Реле в аппаратной переводит вход на сводку. Пока видна метка 22:14,
// пропадает треск неустойчивой линии, остаётся сам зал.
inline void Bulletin(Pcm& Out)
{
    Tap(Out,RelayMs,.66,.39,483.,true);
    Tap(Out,RelayMs+31,.62,.24,297.);
    constexpr int At=RelayMs+46,Span=FlashMs-At-15;
    Place(Out,At,Span,.03,[Cable=Air{}](int N) mutable
    {
        const int T=At*Ms+N;
        const double Gate=Soft(StampMs*Ms-T,52*Ms)+Soft(T-StampEndMs*Ms,43*Ms);
        const double Static=Cable.Band(Noise(N-641),.075,.72);
        return Gate*Soft(N,9*Ms)*Soft(Span*Ms-N,319*Ms)*Static*(613.+1600.*Soft(StampMs*Ms-T,237*Ms));
    });
}

// Патрульная машина за стеной. Визг сирены и шум шин приходят слева,
// в середине проезда высота резко падает, на выезде теряется верх.
inline void Patrol(Pcm& Out)
{
    constexpr int At=3230,Span=5730;
    double Angle=0.,Prev[2]{};
    Air Tyres,Wall;
    for (int N=0;N<Span*Ms;N+=4)
    {
        const double T=double(N)/Cafe::Rate;
        const double Pan=Soft(N-950*Ms,3710*Ms);
        const double Doppler=1.04-.093*Soft(N-2620*Ms,497*Ms);
        const double Hz=827.+201.*std::sin(Cafe::Tau*T*.76);
        Angle+=4.*Cafe::Tau*Hz*Doppler/Cafe::Rate;
        const double Road=Tyres.Band(Noise(N+19311),.012,.22);
        const double Tone=Wall.Band(std::sin(Angle)+.27*std::sin(Angle*2.),.008,.29-.12*Pan);
        const double Gain=Soft(N,2711*Ms)*Soft(Span*Ms-N,3019*Ms);
        for (int Ch:{0,1})
        {
            const double Next=Gain*(Ch ? .31+.69*Pan:1.-.69*Pan)*(747.*Tone+1460.*Road);
            for (int I=0;I<4;++I)
            {
                auto& Sample=Out[2*(At*Ms+N+I)+Ch];
                Sample=MixPcm(Sample,Prev[Ch]+(Next-Prev[Ch])*I/4.);
            }
            Prev[Ch]=Next;
        }
    }
}
}

// Два хода затвора, раннее отражение от экрана. Включается по нажатию
// собственной очередью, поэтому кадр можно снять в любой точке окна.
inline Detail::Pcm Click()
{
    Detail::Pcm Out(ClickMs*96);
    for (int At:{0,39,73})
    {
        const double Gain=At==0 ? 1.:At==39 ? .71:.18;
        Detail::Place(Out,At,87,At==73 ? -.47:.36,[=,Blade=Detail::Air{},Case=Detail::Air{}](int N) mutable
        {
            const double White=Detail::Noise(N+1607*At);
            const double Edge=Blade.Band(White,.19,.9)*std::exp(-N/107.);
            const double Body=Case.Band(White,.046,.32)*std::exp(-N/411.);
            return Gain*(6930.*Edge+5230.*Body);
        });
    }
    return Out;
}

inline std::vector<int16_t> Sound(const Take& V)
{
    const int Span=SpanMs(V);
    if (!Span) return {};
    auto Out=Detail::Hall(Span,int(V.Now)*574061+(V.WashCycle()%4096)*8191);
    switch (V.Now)
    {
    case Phase::Entry:
        Detail::Shoes(Out,93,-.55,.31);
        Detail::Shoes(Out,558,-.24,.28);
        Detail::Rustle(Out,2*BeatMs+147,V.Stub ? 381:681,.32,.48);
        break;
    case Phase::Search:
        Detail::Hinge(Out);
        break;
    case Phase::Source:
        if (!V.Caught) Detail::Rustle(Out,81,469,-.31,.63);
        Detail::Tap(Out,V.Caught ? 74:554,V.Caught ? .32:-.39,.32,366.);
        Detail::Rustle(Out,BeatMs+210,431,V.Pick==2 ? .31:-.41,.46);
        break;
    case Phase::Flash:
        Detail::Bulletin(Out);
        break;
    case Phase::After:
        Detail::Patrol(Out);
        break;
    default:break;
    }
    return Out;
}
}
