// №72 «Чемодан на двоих». Ангар «Сосен». Стерео PCM16 LR 48 кГц.
// Утюг зовёт напарника своим дублем. При отсутствии записи остаётся субтитр.
#pragma once
#include "PosadkaCargoRun.h"
#include "PosadkaRelaySound.h"

namespace PosadkaCargo::Foley
{
inline constexpr int BeatMs=int(Seconds*1000.+.5),LidMs=1450,LatchMs=550,ShotMs=2720;
static_assert(BeatMs==2400 && ShotMs>BeatMs && ShotMs+1780<2*BeatMs);
inline int SpanMs(const Take& V)
{
    return V.Now==Phase::Latch ? 1200:V.Now==Phase::Call ? 1450:V.Parts()*BeatMs;
}
inline bool Remote(Voice Who){return Who==Voice::Tsarev || Who==Voice::Bpanchik;}

namespace Detail
{
namespace Room=PosadkaRelay::Foley::Detail;
namespace Cafe=PosadkaCafe::WindowSound;
using Cafe::Air;
using Cafe::Pcm;
using Cafe::Ms;
using Cafe::Rate;
using Cafe::Noise;
using Cafe::Soft;
using Cafe::Tau;
using Room::MixPcm;
using Room::Tap;
using Room::Rustle;

// Тот же ангар, что слышали через окно проходной. Внутри ближе
// низ двигателя. С началом разбега он перебивает шум у стола.
inline Pcm Engine(Phase P,int Span)
{
    using Last=PosadkaRelay::Phase;
    auto Out=Room::Hangar(P==Phase::Entry ? Last::Entry:P==Phase::Alarm ? Last::Answer:Last::Find,Span);
    const bool Surge=P==Phase::Call || P==Phase::After;
    double Spin=0.,LastSample=0.;
    Air Intake;
    for (int I=6*Ms;I<(Span-6)*Ms;I+=4)
    {
        const double Throttle=P==Phase::Call ? Soft(I,901*Ms):P==Phase::After ? Soft(4130*Ms-I,2330*Ms):0.;
        Spin+=Tau*4.*(36.4+20.*Throttle)/Rate;
        const double Airflow=Intake.Band(Noise(I+5261*int(P)),.012,.18);
        const double Fade=Soft(I-6*Ms,52*Ms)*Soft((Span-6)*Ms-I,89*Ms);
        const double Next=Fade*(Surge ? .73+Throttle:.38)*(709.*std::sin(2.*Spin)+
            311.*std::sin(3.*Spin)+(1710.+680.*std::sin(Spin))*Airflow);
        for (int N=0;N<4;++N)
        {
            const double Sample=LastSample+(Next-LastSample)*N*.25;
            const int At=2*(I+N);
            Out[At]=MixPcm(Out[At],Sample);
            Out[At+1]=MixPcm(Out[At+1],.71*Sample);
        }
        LastSample=Next;
    }
    return Out;
}

// Полозья по стойке, глухой удар об ограничитель. При перехвате
// закрытого чемодана к Антону уходит и звук ручки.
inline void Slide(Pcm& Out,bool Away)
{
    const double Side=Away ? .47:-.31;
    Tap(Out,85,-Side,.41,256.);
    Cafe::Place(Out,94,1424,Side,[=,Scrape=Air{},Timber=Air{},Turn=0.](int N) mutable
    {
        const double Speed=Soft(N,319*Ms)*Soft(1424*Ms-N,415*Ms);
        const double Near=Away ? 1.-.51*N/(1424*Ms):.45+.55*N/(1424*Ms);
        Turn+=Tau*(31.+192.*Speed)/Rate;
        const double Grind=Scrape.Band(Noise(N+(Away ? 373:17)),.019,.34);
        const double Rasp=Timber.Band(Noise(N-732),.004,.046);
        return Near*Speed*((2900.+1350.*std::sin(Turn))*Grind+7120.*Rasp);
    });
    Tap(Out,Away ? 1175:1490,Side,Away ? .46:.71,Away ? 235.:121.,Away);
    Rustle(Out,Away ? 813:176,534,Side,.75);
}

inline void Shut(Pcm& Out,int Strap)
{
    // Петля заедает перед посадкой крышки. Ручка ложится после удара.
    Cafe::Place(Out,300,LidMs-300,.16,[Hinge=Air{},Turn=0.](int N) mutable
    {
        const double Fade=Soft(N,248*Ms)*Soft(1150*Ms-N,41*Ms);
        const double Drag=Hinge.Band(Noise(841-N),.0003,.004);
        Turn+=Tau*(380.+147.*Fade+213.*Drag)/Rate;
        return Fade*((270.+5380.*std::abs(Drag))*std::sin(Turn)+353.*Noise(N+147));
    });
    Tap(Out,LidMs,-.09,1.02,109.);
    Tap(Out,LidMs+73,.23,.38,329.,true);
    const double Pan=Strap==1 ? -.82:-.33;
    Rustle(Out,2800,875,Pan,Strap==1 ? 1.02:.78);
    Tap(Out,3610,Pan,Strap==1 ? .58:.32,473.,true);
}

inline void Clasp(Pcm& Out,int Side)
{
    const double Pan=Side==1 ? -.78:.78;
    Rustle(Out,94,354,Pan,.48);
    Tap(Out,LatchMs,Pan,.89,Side==1 ? 720.:652.,true);
    Tap(Out,LatchMs+32,Pan,.46,Side==1 ? 183.:157.);
    Rustle(Out,793,280,-.25*Pan,.34);
}

// Один выстрел слева. Ранний отклик железа с противоположной стороны,
// механика и более долгий спад рассеянного звука под сводом.
// На секунду теряется фон, остаётся звон. Возвращаем мотор до диалога.
inline void Report(Pcm& Out)
{
    for (int I=0;I<1780*Ms;++I)
    {
        const double Gain=.09+.91*Soft(I-483*Ms,1297*Ms);
        for (int Ear:{0,1})
        {
            auto& S=Out[2*(ShotMs*Ms+I)+Ear];
            S=MixPcm(0,Gain*S);
        }
    }
    Cafe::Place(Out,ShotMs,242,-.91,[Blast=Air{}](int N) mutable
    {
        const double T=double(N)/Rate;
        const double Front=Blast.Band(Noise(3181-N),.026,.94);
        const double Body=std::sin(Tau*T*(175.-215.*T));
        return 16720.*Front*std::exp(-T/.009)+8020.*Body*std::exp(-T/.034);
    });
    Tap(Out,ShotMs+51,-.86,.42,957.,true);
    Tap(Out,ShotMs+88,-.82,.31,326.,true);
    for (int Ear:{-1,1})
    {
        const int Delay=Ear==1 ? 24:67;
        Cafe::Place(Out,ShotMs+Delay,1110,.91*Ear,[=,Shell=Air{},Cloud=Air{}](int N) mutable
        {
            const double T=double(N)/Rate;
            const double Wall=Shell.Band(Noise(3181-N),.015,.45);
            const double Tail=Cloud.Band(Noise(N+4153*Ear),.012,.23);
            return (Ear==1 ? 7870.:4580.)*Wall*std::exp(-T/.041)+
                5710.*Tail*std::exp(-T/.215)*Soft(N,74*Ms);
        });
    }
    Cafe::Place(Out,ShotMs+45,1610,-.28,[](int N)
    {
        return 560.*std::sin(Tau*N*3072./Rate)*Soft(N,73*Ms)*Soft(1610*Ms-N,1330*Ms);
    });
    Rustle(Out,ShotMs+373,578,-.52,.51);
}
}

inline std::vector<int16_t> Sound(const Take& V)
{
    const int Span=SpanMs(V);
    if (!Span) return {};
    auto Out=Detail::Engine(V.Now,Span);
    switch (V.Now)
    {
    case Phase::Entry:Detail::Slide(Out,false);break;
    case Phase::Close:Detail::Shut(Out,V.Strap);break;
    case Phase::Latch:Detail::Clasp(Out,V.Side);break;
    case Phase::Alarm:Detail::Slide(Out,true);break;
    case Phase::Call:
    {
        // Пружина реле под самой лампой. Щелчок совпадает с открытием окна.
        const int At=int(V.Start()*1000.+.5);
        Detail::Tap(Out,At,-.79,.98,836.,true);
        Detail::Room::SignalNoise(Out,At+9,Span-At-73,0);
        break;
    }
    case Phase::After:
        // При нажатии на первом кадре предыдущая очередь ещё не дошла
        // до фронта сигнала. В остальных случаях щелчок звучит только в Call.
        if (V.CarryClick) Detail::Tap(Out,0,-.79,.98,836.,true);
        Detail::Report(Out);
        break;
    default:break;
    }
    for (int I=0;I<V.Parts();++I)
    {
        const auto Speaker=V.Say(I).Actor;
        if (!Remote(Speaker)) continue;
        const int First=I;
        while (I+1<V.Parts() && V.Say(I+1).Actor==Speaker) ++I;
        Detail::Room::SignalNoise(Out,First*BeatMs+18,(I-First+1)*BeatMs-36,0);
    }
    return Out;
}
}
