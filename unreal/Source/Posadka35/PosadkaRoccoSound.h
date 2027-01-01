// №87. Три залпа над стадионом. Свист и движения рук звучат в отдельной
// очереди, чтобы нажатие не сдвигало ни залпы, ни тишину между ними.
#pragma once
#include "PosadkaRoccoRun.h"
#include "PosadkaWharfSound.h"

namespace PosadkaRocco::Foley
{
inline constexpr int BeatMs=int(Seconds*1000.+.5),ListenMs=int(ListenSeconds*1000.+.5);
inline constexpr int BurstMs[]={200,1280,4800};
inline constexpr int TailMs=820;
static_assert(BeatMs==3000 && BurstMs[1]+TailMs<2200 && BurstMs[2]+TailMs<ListenMs);
inline int SpanMs(const Take& V)
{
    if (V.Now==Phase::Listen) return ListenMs;
    return V.Waiting() ? Take::WashSeconds*1000:V.Parts()*BeatMs;
}

namespace Detail
{
using namespace PosadkaWharf::Foley::Detail;

// Сначала короткий треск, затем низкий удар и более глухие отражения
// от противоположной трибуны. Для каждого залпа своя россыпь искр.
inline void Burst(Pcm& Out,int At,double Side,double Gain)
{
    for (int Lag:{0,106,237})
    {
        const double Level=Gain*(Lag==0 ? 1.:Lag==106 ? .36:.19);
        Place(Out,At+Lag,TailMs-Lag-1,Lag ? -Side:Side,
            [=,Body=Air{},Crack=Air{}](int N) mutable
        {
            const double T=double(N)/Rate;
            const double Raw=Noise(At*Ms+N);
            const double Bass=Body.Band(Raw,.001,.022);
            const double Snap=Crack.Band(Raw,.056,Lag ? .22:.78);
            const double Boom=std::sin(Tau*(102.*T+.9*(1.-std::exp(-63.*T))));
            return Level*(11800.*Snap*std::exp(-71.*T)+
                31800.*Bass*std::exp(-6.*T)+3510.*Boom*std::exp(-22.*T));
        });
    }
    for (int I=0;I<17;++I)
    {
        const int Seed=At+193*I;
        const int Delay=302+int(216.*Noise(Seed));
        Place(Out,At+Delay,89,Side+.3*Noise(Seed+5),[=,Fizz=Air{}](int N) mutable
        {
            return Gain*2630.*Fizz.Band(Noise(Seed+N),.08,.74)*std::exp(-N/722.);
        });
    }
}

inline void Paws(Pcm& Out,int At,double Side,double Gain)
{
    Rustle(Out,At,124,Side,Gain);
    Tap(Out,At+17,Side,.22*Gain,168.);
    Tap(Out,At+66,Side,.13*Gain,203.);
}
}

// N отсчитывается с единицы. Второй свист чуть короче первого.
// За 300 мс между ближайшими краями двух окон хвост успевает затихнуть.
inline Detail::Pcm Response(int Pick,int N)
{
    using namespace Detail;
    if (Pick<1 || Pick>3 || (N!=1 && !(N==2 && Pick==3))) return {};
    if (Pick==3)
    {
        constexpr int Duration=275;
        Pcm Out(Duration*96);
        const int Span=N==1 ? 239:207;
        Place(Out,4,Span,-.09,[=,Breath=Air{},Angle=0.](int I) mutable
        {
            const double Attack=Soft(I,28*Ms),End=Soft(Span*Ms-I,53*Ms);
            const double Airflow=Breath.Band(Noise(I+N*8011),.19,.78);
            Angle+=Tau*(1381.+213.*Attack+117.*End+N*37.+25.*Airflow)/Rate;
            return Attack*End*(3170.*std::sin(Angle)+297.*std::sin(Angle*2.)+850.*Airflow);
        });
        return Out;
    }
    Pcm Out(534*96);
    if (Pick==2)
    {
        Rustle(Out,4,176,.45,.71);
        Tap(Out,24,.35,.34,979.,true);
        Tap(Out,49,.38,.52,1632.,true);
        Tap(Out,133,.31,.14,765.,true);
    }
    else
    {
        // Только пуск механизма. Голос на старой записи звучит в Source.
        Tap(Out,7,-.23,.37,255.);
        Tap(Out,45,-.26,.24,151.);
        Place(Out,48,468,-.24,[Roller=Air{},Angle=0.](int I) mutable
        {
            const double Speed=Soft(I,83*Ms);
            Angle+=Tau*Speed*92./Rate;
            return Speed*Soft(468*Ms-I,214*Ms)*(432.*std::sin(Angle)+
                (1490.+520.*std::sin(Angle*.17))*Roller.Band(Noise(I-3481),.046,.43));
        });
    }
    return Out;
}

inline Detail::Pcm Sound(const Take& V)
{
    using namespace Detail;
    const int Span=SpanMs(V);
    if (!Span) return {};
    // У дальних рядов тот же открытый воздух, что у сцены в №48.
    auto Out=PosadkaOpenAir::Foley::Detail::Rows(PosadkaOpenAir::Phase::Entrance,Span);
    switch (V.Now)
    {
    case Phase::Entry:
        Sole(Out,581,-.29,.46);
        Sole(Out,1020,.08,.37);
        Paws(Out,8900,.53,.65);
        break;
    case Phase::Choice:case Phase::Review:
        Rustle(Out,689+383*(V.WashCycle()%7),378,.36,.49);
        break;
    case Phase::Source:
        if (V.Pick==1) Rustle(Out,5272,544,-.28,.56);
        else if (V.Pick==2) Rustle(Out,424,752,.33,.72);
        else Tap(Out,5410,-.61,.45,129.);
        break;
    case Phase::Listen:
        Burst(Out,BurstMs[0],-.62,.93);
        Burst(Out,BurstMs[1],.39,1.);
        Burst(Out,BurstMs[2],-.29,.86);
        break;
    case Phase::After:
        if (!V.Matched)
        {
            Paws(Out,112,.36,.88);
            Paws(Out,371,.59,.62);
            Paws(Out,641,.73,.45);
            Sole(Out,904,.16,.54);
            Sole(Out,1230,.34,.41);
        }
        else if (V.Pick==1) Rustle(Out,6114,680,.21,.57);
        else if (V.Pick==2) {Paws(Out,782,.44,.61);Sole(Out,1134,-.27,.46);}
        else
        {
            // Пёс сначала бежит мимо Утюга и лишь за воротами прыгает на сиденье.
            Paws(Out,492,.47,.54);
            Paws(Out,1220,.19,.64);
            Paws(Out,1990,-.18,.69);
            Paws(Out,2650,-.49,.53);
            Paws(Out,3350,-.61,.43);
            Tap(Out,4157,-.54,.57,87.);Rustle(Out,4191,575,-.57,.86);
        }
        break;
    default:break;
    }
    return Out;
}
}
