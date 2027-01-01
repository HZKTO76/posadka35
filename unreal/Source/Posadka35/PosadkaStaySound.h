// №93. Жертва Царёва. Через месяц Утюг один в ночном гараже.
// Входящий заказ и три варианта ответа. PCM16 LR 48 кГц, без речи и музыки.
#pragma once
#include "PosadkaStairsSound.h"
#include "PosadkaPlayout.h"

namespace PosadkaStay::Foley
{
using PosadkaCafe::WindowSound::Pcm;
// Время от начала соответствующей очереди UE.
inline constexpr int OrderMs=500,TouchMs=900,ResultMs=1750,CopyMs=2320,RomaMs=3600;
inline constexpr int MotorMs=4700,HornMs=5200;
inline constexpr int SpanMs(int Id){return Id==45 ? 3000:Id>=46 && Id<=48 ? 6000:0;}

namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaBend::Foley::Detail::Strike;
using PosadkaTerms::Foley::Detail::Cloth;
using PosadkaCafe::IgnitionNoise::Resonance;
inline constexpr int Guard=int(PosadkaPlayout::Margin*1000.+.5);
inline constexpr double Phone=.14;

// Тот же кулер и часы, что в пустом боксе. Секундная стрелка продолжает
// ход во время резерва UE. Первый тик после склейки приходит раньше.
inline Pcm Night(bool First)
{
    const int Offset=First ? 0:SpanMs(45)+Guard;
    const int Span=First ? SpanMs(45):SpanMs(46);
    Pcm Out(Span*Ms*2);
    Air Vent,Wind[2],Door[2];
    double Rotor=Tau*17.8*Offset*.001;
    for (int I=0;I<Span*Ms;++I)
    {
        const int K=I+Offset*Ms;
        Rotor+=Tau*(17.8+.19*std::sin(K*.000047))/Rate;
        const double Hub=76.*std::sin(7.*Rotor)+41.*std::sin(3.*Rotor);
        const double Fan=(491.+59.*std::sin(Rotor))*Vent.Band(Noise(K+81137),.024,.175);
        for (int Ch:{0,1})
        {
            const int N=K+719743*Ch;
            const double Airflow=Wind[Ch].Band(Noise(31739-N),.009,.08);
            const double Draft=Door[Ch].Band(Noise(164377+N),.001,.022);
            Out[2*I+Ch]=Add(0,471.*Airflow+926.*Draft+(Ch ? 1.:.54)*(Hub+Fan));
        }
    }
    for (int At=276;At<Offset+Span;At+=1000)
    {
        if (At<Offset) continue;
        Strike(Out,At-Offset,-.72,At/1000%2 ? 884.:976.,.105,.011);
        Strike(Out,At-Offset+14,-.72,537.,.041,.008);
    }
    return Out;
}

inline void Order(Pcm& Out)
{
    // Вибромотор разгоняется, угол чехла касается столешницы на каждом
    // обороте. Вторая короткая вибрация уже тише.
    for (int At:{OrderMs,OrderMs+379})
    {
        const int Span=At==OrderMs ? 295:194;
        Place(Out,At,Span,Phone,[=,Phase=0.,Case=Air{},Desk=Resonance(114.,.019)](int I) mutable
        {
            const double V=Soft(I,26*Ms)*Soft(Span*Ms-I,63*Ms);
            Phase+=Tau*(79.+92.*V)/Rate;
            const double R=std::sin(Phase);
            const double Touch=std::max(0.,R-.52)*Case.Band(Noise(I+At),.055,.67);
            const double Body=V*(2240.*R+876.*std::sin(2.*Phase)+6520.*Touch);
            return (At==OrderMs ? 1.:.73)*(Body+89.*Desk.Step(V*Touch));
        });
        Strike(Out,At+8,Phone,191.,.126,.024);
    }
    Cloth(Out,1173,844,.31,.53);
    Strike(Out,1637,.36,93.,.122,.071);
}

// Неровный выдох без голоса. Манжета шуршит о край стола, палец
// касается стекла, после упругого щелчка слабо дрожит рамка.
inline void Touch(Pcm& Out)
{
    Place(Out,62,745,.19,[Breath=Air{},Hiss=Air{},Grain=Air{}](int I) mutable
    {
        const double X=Noise(I+76371);
        const double W=Soft(I,104*Ms)*Soft(745*Ms-I,521*Ms);
        const double Gust=.78+16.*std::abs(Grain.Band(X,.00019,.0027));
        return Gust*W*(2170.*Breath.Band(X,.011,.127)+768.*Hiss.Band(X,.077,.54));
    });
    Cloth(Out,363,506,.23,.62);
    Strike(Out,TouchMs,Phone,344.,.37,.012);
    Strike(Out,TouchMs+2,Phone,1843.,.14,.006);
    Strike(Out,TouchMs+12,Phone,128.,.17,.026);
    Cloth(Out,TouchMs+132,528,.14,.44);
}

inline void Notice(Pcm& Out,int At)
{
    const bool Copy=At==CopyMs;
    const double Side=Copy ? .55:Phone;
    const double Hz=Copy ? 783.:At==RomaMs ? 1183.:954.;
    const int Length=At==RomaMs ? 248:151;
    Place(Out,At,Length,Side,[=](int I)
    {
        const double T=double(I)/Rate;
        const double A=Tau*Hz*T*(1.+.093*std::exp(-53.*T));
        const double Fade=Soft(I,2*Ms)*std::exp(-(At==RomaMs ? 22.:36.)*T);
        return Fade*(3280.*std::sin(A)+664.*std::sin(A*1.99));
    });
    Strike(Out,At+2,Side,198.,.105,.028);
    if (Copy)
    {
        Strike(Out,At+98,.57,612.,.19,.018);
        Strike(Out,At+134,.56,248.,.14,.028);
    }
}

// За воротами набирает обороты рядная четвёрка. Две вспышки за оборот,
// по мере сброса газа остаётся глухой отклик обшивки ворот.
inline void Engine(Pcm& Out)
{
    constexpr int Begin=MotorMs-828,Span=6000-Begin-12;
    Place(Out,Begin,Span,-.68,[Phase=.73,Valve=Air{},Pipe=Resonance(87.,.032),
        Block=Resonance(152.,.026),Sheet=Resonance(53.,.043)](int I) mutable
    {
        const double Rise=Soft(I,828*Ms);
        const double Load=Rise*Soft(1513*Ms-I,634*Ms);
        Phase+=(935.+1710.*Load)/(30.*Rate);
        double Fire=0.;
        if (Phase>=1.)
        {
            Phase-=1.;
            Fire=(616.+146.*Noise(I+1387))*Rise*(.42+.58*Load);
        }
        const double Throttle=Valve.Band(Noise(I+68154),.004,.093);
        return Pipe.Step(Fire)+.72*Block.Step(Fire)+.61*Sheet.Step(Fire)+
            1610.*Throttle*Load*std::exp(-3.*Phase);
    });
}

// Короткий гудок дискового сигнала. Сначала дрожит мембрана, затем
// отзываются ворота слева за спиной Утюга и дальняя стена справа.
inline void Horn(Pcm& Out)
{
    constexpr int Span=361;
    Pcm Direct(Span*Ms);
    Air Buzz;
    double Phase=0.;
    for (int I=0;I<Span*Ms;++I)
    {
        const double Press=Soft(I,13*Ms)*Soft(Span*Ms-I,63*Ms);
        const double Rasp=Buzz.Band(Noise(I+41571),.047,.57);
        Phase+=Tau*(385.+25.*Press+3.5*Rasp)/Rate;
        const double Disk=std::sin(Phase)+.57*std::sin(2.*Phase+.45)+
            .36*std::sin(3.*Phase-.28)+.17*std::sin(5.*Phase);
        Direct[I]=Add(0,Press*(4630.*Disk+1110.*Rasp));
    }
    const auto Path=[&](int Delay,double Side,double Gain,double Filter)
    {
        Place(Out,HornMs+Delay,Span,Side,[&Direct,Gain,Filter,Low=0.](int I) mutable
        {
            Low+=Filter*(Direct[I]-Low);
            return Gain*Low;
        });
    };
    Path(0,-.69,1.,.38);
    Path(9,-.34,.23,.17);
    Path(26,.86,.30,.21);
    Path(57,.37,.157,.12);
    Path(112,-.82,.085,.083);
    Strike(Out,HornMs+14,-.79,143.,.19,.093);
    Cloth(Out,HornMs+217,527,.29,.88);
}

inline void Edges(Pcm& Out,bool First)
{
    const int Count=int(Out.size()/2);
    for (int I=0;I<Count;++I)
    {
        const double W=Soft(I-5*Ms,(First ? 89:31)*Ms)*Soft(Count-I-5*Ms,(First ? 42:249)*Ms);
        for (int Ch:{0,1}) Out[2*I+Ch]=Add(0,W*Out[2*I+Ch]);
    }
}
}

inline Pcm Sound(int Id)
{
    if (!SpanMs(Id)) return {};
    const bool First=Id==45;
    auto Out=Detail::Night(First);
    if (First) Detail::Order(Out);
    else
    {
        Detail::Touch(Out);
        Detail::Notice(Out,ResultMs);
        if (Id>=47) Detail::Notice(Out,CopyMs);
        if (Id==48) Detail::Notice(Out,RomaMs);
        Detail::Engine(Out);
        Detail::Horn(Out);
    }
    Detail::Edges(Out,First);
    return Out;
}
}
