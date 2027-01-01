// №84. В кабинете вызов с причала слышен справа от Царёва.
// Стерео PCM16 LE 48 кГц. Замыкание контакта живёт в своей очереди.
#pragma once
#include "PosadkaPriceRun.h"
#include "PosadkaWharfSound.h"

namespace PosadkaPrice::Foley
{
inline constexpr int BeatMs=int(Seconds*1000.+.5),ListenMs=int(ListenSeconds*1000.+.5);
inline constexpr int FirstMs=1050,RepeatMs=3450,RingMs=580,ClickMs=1040;
static_assert(BeatMs==3000 && ListenMs==5400 && Take::Last*1000.+ClickMs<ListenMs);
inline int SpanMs(const Take& V)
{
    if (V.Now==Phase::Listen) return ListenMs;
    return V.Waiting() ? Take::WashSeconds*1000:V.Parts()*BeatMs;
}

namespace Detail
{
using namespace PosadkaWharf::Foley::Detail;

// Магнит втягивает якорь у правого края стойки. Дребезг нарастает
// после контакта, остаётся короткий звон пружины. У обоих вызовов
// один источник, промежуток между началами ровно 115200 отсчётов.
inline const Pcm& Buzzer()
{
    static const auto Sample=[]
    {
        Pcm Out(RingMs*96);
        Tap(Out,0,.67,.43,899.,true);
        PosadkaCafe::WindowSound::Place(Out,2,413,.67,[Cycle=0.,Spring=Air{}](int N) mutable
        {
            const double Pull=Soft(N,42*Ms)*Soft(413*Ms-N,81*Ms);
            Cycle+=Tau*(85.+33.*Pull)/Rate;
            const double Magnet=std::sin(Cycle);
            const double Knock=std::max(0.,Magnet-.84);
            const double Rattle=Spring.Band(Noise(N+9801),.11,.66);
            return Pull*(782.*Magnet+1297.*std::sin(Cycle*3.)+
                619.*std::sin(Cycle*7.)+15390.*Knock*(1.+Rattle));
        });
        Tap(Out,316,.68,.24,712.,true);
        return Out;
    }();
    return Sample;
}

inline void Call(Pcm& Out)
{
    const auto& Sample=Buzzer();
    for (const int At:{FirstMs,RepeatMs})
        for (size_t I=0;I<Sample.size();++I)
        {
            auto& S=Out[At*96+I];
            S=MixPcm(S,Sample[I]);
        }
}

// На открытом канале слышен ветер над водой и слабый фон усилителя.
// После обратного щелчка шорох продолжается под разговором у стойки.
inline void Wire(Pcm& Out,int At,int Span)
{
    Air Speaker,Airflow;
    const int Count=Span*Ms;
    for (int N=0;N<Count;++N)
    {
        const double Rise=Soft(N,36*Ms)*Soft(Count-N,97*Ms);
        const double Gust=Airflow.Band(Noise(N-3391),.00021,.014);
        const double Static=Speaker.Band(Noise(N+5701),.033,.38);
        const double Sample=Rise*((568.+11801.*std::abs(Gust))*Static+442.*Gust+
            124.*std::sin(Tau*49.9*N/Rate));
        const int I=2*(At*Ms+N);
        Out[I]=MixPcm(Out[I],.57*Sample);
        Out[I+1]=MixPcm(Out[I+1],Sample);
    }
}
}

// Успешное нажатие. Пластиковая клавиша, отскок контакта и выход на линию.
// Этот отклик не перезапускает вызов и не создаёт речь дежурного.
inline Detail::Pcm Click()
{
    using namespace Detail;
    Pcm Out(ClickMs*96);
    Tap(Out,6,.53,.47,245.);
    Tap(Out,61,.62,.28,941.,true);
    Tap(Out,83,.63,.12,858.,true);
    PosadkaCafe::WindowSound::Place(Out,89,198,.63,[Gate=Air{}](int N) mutable
    {
        return 9341.*Gate.Band(Noise(71113-N),.08,.57)*std::exp(-N/1863.);
    });
    Wire(Out,172,ClickMs-181);
    return Out;
}

inline Detail::Pcm Sound(const Take& V)
{
    const int Span=SpanMs(V);
    if (!Span) return {};
    auto Out=Detail::Room(Span,83+int(V.Now)*19+V.WashCycle(),true);
    using Detail::Rustle;
    using Detail::Tap;
    switch (V.Now)
    {
    case Phase::Entry:
        Rustle(Out,436,372,-.42,.39);
        Detail::Sole(Out,2692,.44,.49);
        Tap(Out,5881,.04,.27,202.);
        Rustle(Out,8530,641,.11,.48);
        break;
    case Phase::Choice:case Phase::Review:
        Rustle(Out,1751+(V.WashCycle()%5)*536,621,-.21,.36);
        break;
    case Phase::Source:
        if (V.Pick==1)
        {
            // Утюг касается телефона, оставленного слева на стойке.
            Rustle(Out,42,325,-.43,.46);
            Tap(Out,474,-.5,.23,515.);
            Tap(Out,539,-.43,.11,201.);
        }
        else
        {
            // Батя отходит от окна. Для панорамы последних шагов за десятой
            // секундой используем локальный буфер в конце очереди.
            constexpr int Start=8640,Last=2297;
            // После касания подмётки остаётся отклик носка (118+253 мс)
            // и до 25 отсчётов задержки на дальнем канале.
            static_assert(Start+Last+372<4*BeatMs);
            Detail::Pcm Steps(96*(4*BeatMs-Start));
            Detail::Sole(Steps,88,-.09,.63);
            Detail::Sole(Steps,656,-.21,.51);
            Detail::Sole(Steps,1214,-.35,.38);
            Detail::Sole(Steps,1740,-.46,.31);
            Detail::Sole(Steps,Last,-.57,.23);
            for (size_t I=0;I<Steps.size();++I)
            {
                auto& S=Out[Start*96+I];
                S=Detail::MixPcm(S,Steps[I]);
            }
        }
        break;
    case Phase::Listen:Detail::Call(Out);break;
    case Phase::After:
        if (V.Matched) Detail::Wire(Out,17,Span-42);
        Rustle(Out,585,441,.52,.47);
        Detail::Sole(Out,5389,.53,.42);
        Tap(Out,8472,.37,.22,157.);
        if (V.Pick==1)
        {
            // Утюг выключает диктофон, только когда Гоша уже подтвердил долг.
            Detail::Pcm End(96*350);
            Rustle(End,0,271,-.41,.49);
            Tap(End,90,-.51,.25,301.);
            for (size_t I=0;I<End.size();++I)
            {
                auto& S=Out[17550*96+I];
                S=Detail::MixPcm(S,End[I]);
            }
        }
        break;
    default:break;
    }
    return Out;
}
}
