// №86. Ночная крыша, ограждение, вентиляция и металлический шкаф.
// Стерео 48 кГц. Замок звучит отдельно от ветра и не сдвигает речь.
#pragma once
#include "PosadkaRoofRun.h"
#include "PosadkaWharfSound.h"

namespace PosadkaRoof::Foley
{
inline constexpr int BeatMs=int(Seconds*1000.+.5),ListenMs=int(ListenSeconds*1000.+.5);
inline constexpr int GustMs=3300,QuietMs=4100,StrikeMs=4250,ClickMs=455;
static_assert(BeatMs==3000 && ListenMs==5400 && StrikeMs+760<ListenMs && QuietMs+ClickMs<ListenMs);
inline int SpanMs(const Take& V)
{
    if (V.Now==Phase::Listen) return ListenMs;
    return V.Waiting() ? Take::WashSeconds*1000:V.Parts()*BeatMs;
}

namespace Detail
{
using namespace PosadkaWharf::Foley::Detail;

// Турбулентность у кромки парапета, отражённый гул города и низкие
// обороты привода слева. Общая огибающая, независимый шум в двух ушах.
inline Pcm Outside(int Span,int Cycle)
{
    const int Seed=(Cycle%4096)*20173;
    Pcm Out(96*Span);
    for (int Ch:{0,1})
    {
        Air Gust,Roof,City;
        double Prev=0.,Blade=0.;
        for (int N=5*Ms;N<(Span-5)*Ms;N+=6)
        {
            const double Drift=Gust.Band(Noise(N+Seed),.00023,.002);
            const double Flow=Roof.Band(Noise(Seed-N+1393*Ch),.019,.46);
            const double Road=City.Band(Noise(N-Seed-3147),.001,.069);
            Blade+=6.*Tau*(24.4+Drift*4.)/Rate;
            const double Fan=97.*std::sin(Blade*5.+Ch*.21)+167.*std::sin(Blade*2.+Ch*.11);
            const double Wind=(361.+8350.*std::abs(Drift))*Flow;
            const double Gate=Soft(N-5*Ms,88*Ms)*Soft((Span-5)*Ms-N,122*Ms);
            const double Next=Gate*(Wind+Road*804.+(Ch ? .41:1.)*Fan);
            for (int J=0;J<6;++J) Out[2*(N+J)+Ch]=MixPcm(0,Prev+(Next-Prev)*J/6.);
            Prev=Next;
        }
    }
    return Out;
}

// Порыв подхватывает край ленты и крутит её вокруг стойки. Низкая
// полоса слышна с обеих сторон, шорох и хлопки ближе к правой руке.
inline void Squall(Pcm& Out)
{
    static_assert(GustMs==int(Take::First()*1000.+.5) && QuietMs==int(Take::Last()*1000.+.5));
    constexpr int Span=QuietMs-GustMs;
    // Нарастание у вытяжки совпадает с движением флажка ещё до хлопка.
    Take Flag;
    Flag.Cut(Phase::Listen);
    PosadkaCafe::WindowSound::Place(Out,2450,2390,-.47,[Flag,Wake=Air{}](int N) mutable
    {
        Flag.T=2.45+double(N)/Rate;
        return (Flag.Wind()-.05)*1532.*Wake.Band(Noise(926-N),.008,.127);
    });
    PosadkaCafe::WindowSound::Place(Out,GustMs,Span-1,.42,[Bass=Air{},Edge=Air{},Roll=0.](int N) mutable
    {
        const double Push=Soft(N,87*Ms)*Soft((Span-1)*Ms-N,223*Ms);
        Roll+=Tau*(7.9+6.4*Push)/Rate;
        const double Wake=Bass.Band(Noise(31313+N),.0009,.029);
        const double Cloth=Edge.Band(Noise(6037-N),.081,.58);
        return Push*(8210.*Wake+(956.+397.*std::sin(Roll))*Cloth);
    });
    for (int At:{0,141,329,556})
    {
        PosadkaCafe::WindowSound::Place(Out,GustMs+At,93,.38,[=,Cotton=Air{}](int N) mutable
        {
            const double Flap=Cotton.Band(Noise(N+At*Ms),.034,.74);
            return 4020.*Flap*std::exp(-N/815.)*Soft(N,2*Ms);
        });
    }
}
}

// Ветер раскачивает незакреплённую створку. Тяга скребёт по кромке,
// затем крышка ударяется о корпус. Сначала слышен лист, после него засов.
inline const Detail::Pcm& Latch()
{
    using namespace Detail;
    static const auto Sample=[]
    {
        Pcm Out(ListenMs*96);
        PosadkaCafe::WindowSound::Place(Out,GustMs+43,854,.34,[Drag=Air{},Angle=0.](int N) mutable
        {
            const double Load=Soft(N,552*Ms)*Soft(854*Ms-N,73*Ms);
            Angle+=Tau*(274.+333.*Load)/Rate;
            return Load*(752.*std::sin(Angle)+1026.*Drag.Band(Noise(N+7523),.04,.41));
        });
        Tap(Out,StrikeMs,.42,.68,169.,true);
        Tap(Out,StrikeMs+53,.32,.32,890.,true);
        Tap(Out,StrikeMs+184,.45,.18,238.);
        PosadkaCafe::WindowSound::Place(Out,StrikeMs,760,.43,[](int N)
        {
            const double T=double(N)/Rate;
            return 1690.*std::sin(Tau*217.*T)*std::exp(-T*7.3)+
                2110.*std::sin(Tau*849.*T)*std::exp(-T*15.7)+
                1180.*std::sin(Tau*1397.*T)*std::exp(-T*33.);
        });
        return Out;
    }();
    return Sample;
}

// Прижатая ладонью ручка гасит звон. Сохраняются сдвиг рукава,
// сжатие уплотнителя и короткий отскок пружины.
inline Detail::Pcm Click()
{
    using namespace Detail;
    Pcm Out(ClickMs*96);
    Rustle(Out,3,221,.19,.74);
    Tap(Out,45,.34,.29,118.);
    Tap(Out,140,.32,.13,399.);
    return Out;
}

inline Detail::Pcm Sound(const Take& V)
{
    using namespace Detail;
    const int Span=SpanMs(V);
    if (!Span) return {};
    auto Out=Outside(Span,86+int(V.Now)*43+V.WashCycle());
    switch (V.Now)
    {
    case Phase::Entry:
        Sole(Out,289,V.Signal&2 ? -.41:.21,.51);
        Rustle(Out,1145,412,-.34,.36);
        Sole(Out,3962,-.63,.33);
        break;
    case Phase::Listen:Squall(Out);break;
    case Phase::After:
        // Гоша делает шаг к шкафу, только если услышал удар.
        if (!V.Matched)
        {
            Sole(Out,891,.51,.41);
            Sole(Out,1426,.29,.57);
            Rustle(Out,2262,554,.23,.42);
        }
        else Rustle(Out,8440,372,-.63,.27);
        break;
    case Phase::Choice:case Phase::Review:
        Rustle(Out,941+301*(V.WashCycle()%6),362,-.23,.45);
        break;
    case Phase::Source:
        // Телефон достаёт активный герой. Ответ Ромы проходит фильтр
        // связи только на этапе наложения голоса.
        Rustle(Out,188,314,V.Signal&2 ? -.48:.21,.61);
        if (V.Pick!=2)
        {
            Tap(Out,7032,.18,.15,1384.,true);
            Tap(Out,7067,.14,.11,977.,true);
        }
        break;
    default:break;
    }
    return Out;
}
}
