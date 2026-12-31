// №70 «Заявки до полуночи». Мастерская из №59. Стерео PCM16 LR 48 кГц.
#pragma once
#include "PosadkaMidnightRun.h"
#include "PosadkaFundSound.h"

namespace PosadkaMidnight::Foley
{
inline constexpr int BeatMs=int(Seconds*1000.+.5),ButtonMs=350;
static_assert(BeatMs==2400);
inline int SpanMs(const Take& V){return V.Now==Phase::Count ? 3000:V.Parts()*BeatMs;}

namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaFund::Foley::Detail::Button;
using PosadkaFund::Foley::Detail::Fabric;
using PosadkaFund::Foley::Detail::Rustle;
using PosadkaFund::Foley::Detail::Tap;
using PosadkaMothersYard::Foley::Detail::Letter;
using PosadkaOpenAir::Foley::Detail::MixPcm;

// За воротами проходит автовоз. Дизель под тягой, шины по стыку плит,
// два близких моста полуприцепа и ответ незатянутой рампы на удар.
inline void Transport(Pcm& Out,int Start,double Level)
{
    constexpr int Span=4020;
    Air Exhaust,Road;
    double Shaft=0.,Last=0.;
    for (int N=0;N<Span*Ms;N+=6)
    {
        const double Across=Soft(N,Span*Ms);
        Shaft+=6.*Tau*(49.-6.*Across)/Rate;
        const double Throat=Exhaust.Band(Noise(N+Start*43),.008,.13);
        const double Tyres=Road.Band(Noise(11513-N),.024,.31);
        const double Engine=751.*std::sin(Shaft)+573.*std::sin(2.*Shaft)+
            (1840.+841.*std::sin(Shaft))*Throat;
        const double Fade=Soft(N,1420*Ms)*Soft(Span*Ms-N,1990*Ms);
        const double Value=Level*Fade*((1.-.61*Across)*Engine+934.*Tyres);
        for (int I=0;I<6;++I)
        {
            const int J=2*(Start*Ms+N+I);
            const double V=Last+(Value-Last)*I/6.;
            Out[J]=MixPcm(Out[J],V*(1.-.53*Across));
            Out[J+1]=MixPcm(Out[J+1],V*(.31+.69*Across));
        }
        Last=Value;
    }
    for (int T:{1211,1645,2797,2943})
    {
        const double Pan=T<2000 ? -.54:.52;
        Tap(Out,Start+T,Pan,.18*Level,79.);
        Tap(Out,Start+T+62,Pan,.105*Level,443.,true);
    }
}

// Короткая вибрация смартфона отдаёт в стол. Дальнее ухо слышит
// ослабленный отклик. Стекло под пальцем даёт шорох вместо кнопки.
inline void Phone(Pcm& Out,int At,double Side)
{
    PosadkaCafe::WindowSound::Place(Out,At,124,Side,[Motor=0.,Buzz=Air{}](int N) mutable
    {
        const double Spin=Soft(N,13*Ms)*Soft(124*Ms-N,78*Ms);
        Motor+=Tau*(107.+83.*Spin)/Rate;
        return Spin*(2190.*std::sin(Motor)+791.*std::sin(Motor*2.)+
            1980.*Buzz.Band(Noise(N+139),.13,.56));
    });
}

inline void Browse(Pcm& Out,int Item)
{
    if (Item==1)
    {
        Tap(Out,630,-.57,.24,721.);
        PosadkaCafe::WindowSound::Place(Out,800,600,-.56,[Glass=Air{}](int N) mutable
        {
            const double Velocity=Soft(N,219*Ms)*Soft(600*Ms-N,310*Ms);
            return 2350.*Velocity*Glass.Band(Noise(1691+N),.18,.86);
        });
        Phone(Out,1400,-.55);
        Tap(Out,1810,-.52,.16,571.);
    }
    else
    {
        // Тетрадь цепляется за шов верстака, обложка идёт с запозданием.
        Fabric(Out,527,566,-.44,2710.);
        Letter(Out,870,477,-.52,.68);
        Rustle(Out,1110,497,.17,.73);
        Tap(Out,1600,.19,.43,141.);
        Letter(Out,BeatMs+341,681,.17,.54);
    }
}

inline void GuideClicks(Pcm& Out,int TargetMs)
{
    // Два лёгких щелчка предварительного отсчёта. В центре окна
    // слышен более сильный удар реле с коротким отскоком контакта.
    for (int N:{2,1}) Tap(Out,TargetMs-500*N,.25,.37,681.,true);
    Tap(Out,TargetMs,.25,1.05,326.);
    Tap(Out,TargetMs+37,.25,.41,1007.,true);
}

inline void OnAir(Pcm& Out,int Sent)
{
    if (Sent==3)
    {
        Tap(Out,ButtonMs,.76,.39,643.);
        Phone(Out,ButtonMs+21,.73);
        Fabric(Out,811,648,.61,2310.);
        return;
    }
    // На помощь к клавише тянется Утюг. Обычную передачу ведёт Царёв.
    const double Side=Sent==2 ? -.57:.54;
    Fabric(Out,47,287,Side,2460.);
    Button(Out,ButtonMs,false);
    Button(Out,ButtonMs+168,true);
    PosadkaCafe::WindowSound::Place(Out,ButtonMs+7,140,.02,[Cable=Air{}](int N) mutable
    {
        const double Contact=Cable.Band(Noise(801+N),.051,.42);
        return Soft(140*Ms-N,133*Ms)*(2240.*std::sin(Tau*71.*N/Rate)+4070.*Contact);
    });
    Rustle(Out,932,441,Side,.53);
}
}

inline std::vector<int16_t> Sound(const Take& V)
{
    using namespace Detail;
    const int Span=SpanMs(V);
    if (!Span) return {};
    using Room=PosadkaAdvance::Phase;
    // В ожидании сигнала и в эфире компрессор отключается.
    const auto Tone=V.Now==Phase::Count ? Room::Trial:V.Now==Phase::Broadcast ? Room::Live:
        V.Now==Phase::Inspect ? Room::Inspect:V.Now==Phase::Entry ? Room::Entry:Room::Answer;
    auto Out=PosadkaAdvance::Foley::Detail::Garage(Tone,Span);
    switch (V.Now)
    {
    case Phase::Entry:
        Transport(Out,217,1.);
        Phone(Out,253,-.52);
        Fabric(Out,BeatMs+236,574,.53,2270.);
        break;
    case Phase::Inspect:Browse(Out,V.Item);break;
    case Phase::Debate:
        Rustle(Out,113,427,-.41,.65);
        Tap(Out,613,.48,.39,134.);
        Transport(Out,2783,.51);
        break;
    case Phase::Count:GuideClicks(Out,int(V.Target()*1000.+.5));break;
    case Phase::Miss:
        Detail::Button(Out,81,true);
        Fabric(Out,368,711,-.56,2450.);
        break;
    case Phase::Broadcast:OnAir(Out,V.Sent);break;
    default:break;
    }
    return Out;
}
}
