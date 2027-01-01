// №85 «Барская милость». Ветер у стекла, механизм лифта, настольный магнитофон.
// В Listen катушки играют отдельно, чтобы остановить только их. Стерео 48 кГц.
#pragma once
#include "PosadkaGraceRun.h"
#include "PosadkaGraceProps.h"
#include "PosadkaPenthouseChime.h"

namespace PosadkaGrace::Foley
{
inline constexpr int BeatMs=int(Seconds*1000.+.5),ListenMs=int(ListenSeconds*1000.+.5);
inline constexpr int ClickMs=490,RoofMs=14721,ChimeMs=6400;
static_assert(BeatMs==3000 && ListenMs==5400 && Take::Release*1000.+ClickMs<ListenMs);
inline int SpanMs(const Take& V)
{
    if (V.Now==Phase::Listen) return ListenMs;
    return V.Waiting() ? Take::WashSeconds*1000:V.Parts()*BeatMs;
}

namespace Detail
{
using namespace PosadkaWharf::Foley::Detail;

// За стеклом справа ветер нарастает порывами, в шахте у левой стены
// слышны двигатель и ролики. Гул проходит мимо этажа и снова уходит вниз.
inline Pcm Penthouse(int Span,int Cycle)
{
    Pcm Out(Span*96);
    const int Seed=(Cycle%4096)*7957;
    for (int Ch:{0,1})
    {
        Air Gust,Glass,Guide;
        const int Pass=(1210+Seed%2489)*Ms;
        double Prev=0.,Motor=0.;
        for (int N=5*Ms;N<(Span-5)*Ms;N+=6)
        {
            const double Wind=Gust.Band(Noise(Seed-N),.00014,.001);
            const double Rattle=Glass.Band(Noise(Seed+N-37331*Ch),.004,.129);
            const double Rail=Guide.Band(Noise(N+1157-Seed),.041,.37);
            const double Distance=(N-Pass)/double(Rate);
            const double Near=1./(1.+1.65*Distance*Distance);
            Motor+=6.*Tau*(72.+4.*Near)/Rate;
            const double Lift=Near*(213.*std::sin(Motor)+94.*std::sin(Motor*3.04)+396.*Rail);
            const double Airflow=(557.+19310.*std::abs(Wind))*Rattle;
            const double Gate=Soft(N-5*Ms,79*Ms)*Soft((Span-5)*Ms-N,101*Ms);
            const double Next=Gate*(Ch ? Airflow+.45*Lift:.52*Airflow+Lift);
            for (int J=0;J<6;++J) Out[2*(N+J)+Ch]=MixPcm(0,Prev+(Next-Prev)*J/6.);
            Prev=Next;
        }
    }
    return Out;
}

// Первый вал крутится медленнее второго. На перемотке слышно биение
// обеих щёк, на воспроизведении больше слышен шорох оксидного слоя.
inline void Drive(Pcm& Out,int Span,bool Search,double Center=0.)
{
    PosadkaCafe::WindowSound::Place(Out,7,Span-14,.26,[=,Felt=Air{},Oxide=Air{},Motor=0.](int N) mutable
    {
        const double Rise=Soft(N,Search ? 508*Ms:91*Ms);
        const double Speed=Rise*Soft((Span-14)*Ms-N,Search ? 194*Ms:68*Ms);
        // Частота двигателя независима от радиуса. Биение щёк
        // совпадает с поворотом бобин в GraceStage::Turn.
        Motor+=Tau*(Search ? 254.:57.)*Speed/Rate;
        const double Tape=(Center-double(N+7*Ms)/Rate)*19.05;
        const double Surface=Felt.Band(Noise(99113+N),.026,.155);
        const double Hiss=Oxide.Band(Noise(N-71933),.31,.89);
        const double Wobble=1.+.36*std::sin(Tape/TakeupRadius)+.24*std::sin(Tape/SupplyRadius+.87);
        const double DriveNoise=1370.*Surface*Wobble+339.*std::sin(Motor);
        return Speed*((Search ? 1.:.24)*DriveNoise+(Search ? 521.:384.)*Hiss);
    });
    Tap(Out,16,.19,.26,437.);
}

// Звук склейки нужен и без визуальной метки. Плёнка касается сначала
// направляющей, затем головки. Момент зависит от выбранной дорожки.
inline Pcm SearchTape(int Pick)
{
    Pcm Out(ListenMs*96);
    Take V;
    V.Pick=Pick;
    Drive(Out,ListenMs,true,V.First()+.25);
    const int At=int(std::lround(V.First()*1000.));
    Tap(Out,At,.23,.41,834.);
    Tap(Out,At+71,.29,.22,570.);
    return Out;
}
}

inline const Detail::Pcm& Reels(int Pick)
{
    if (Pick==1)
    {
        static const auto First=Detail::SearchTape(1);
        return First;
    }
    static const auto Second=Detail::SearchTape(2);
    return Second;
}

// Клавиша освобождает прижимной ролик. Фрикцион замедляет вращение,
// в конце пружина возвращает рычаг, пока город продолжает звучать.
inline Detail::Pcm Click()
{
    using namespace Detail;
    Pcm Out(ClickMs*96);
    Tap(Out,6,.28,.59,219.);
    Tap(Out,32,.19,.32,916.,true);
    PosadkaCafe::WindowSound::Place(Out,10,228,.24,[Shoe=Air{},Turn=0.](int N) mutable
    {
        const double Speed=Soft(228*Ms-N,228*Ms);
        Turn+=Tau*(87.+419.*Speed)/Rate;
        return Speed*(640.*std::sin(Turn)+2240.*Shoe.Band(Noise(N+38592),.041,.39));
    });
    Tap(Out,216,.25,.19,281.);
    return Out;
}

inline Detail::Pcm Sound(const Take& V)
{
    using namespace Detail;
    const int Span=SpanMs(V);
    if (!Span) return {};
    auto Out=Penthouse(Span,85+int(V.Now)*31+V.WashCycle());
    switch (V.Now)
    {
    case Phase::Entry:
        Rustle(Out,298,393,-.51,.4);
        Tap(Out,2183,.08,.23,147.);
        Sole(Out,5231,.53,.39);
        // На первой реплике Гоши. До выбора катушки и только при входе.
        PosadkaPenthouse::Chime::AddAt(Out,ChimeMs,PosadkaPenthouse::Chime::Bell(),.41);
        break;
    case Phase::Choice:case Phase::Review:
        Rustle(Out,1845+(V.WashCycle()%6)*303,439,-.37,.41);
        break;
    case Phase::Source:
        if (V.Pick==1)
        {
            Rustle(Out,491,527,.57,.44);
            Tap(Out,1204,.63,.3,228.);
        }
        else
        {
            Rustle(Out,2068,704,-.54,.49);
            Tap(Out,4398,-.24,.2,374.);
            Tap(Out,4918,-.24,.17,360.);
        }
        break;
    case Phase::After:
    {
        if (V.Matched)
        {
            Drive(Out,BeatMs,false);
            // Собачка возвращается на место после выбега диска.
            Tap(Out,BeatMs+83,.18,.26,198.);
        }
        Sole(Out,6529,.61,.4);
        Rustle(Out,8643,490,.48,.49);
        // Два глухих удара прямо над потолком, перед репликой Утюга.
        // Локальная очередь нужна для эффектов за пределами первых 10 с.
        Pcm Roof(96*1200);
        Tap(Roof,0,-.54,.29,72.);
        Tap(Roof,61,.43,.085,105.);
        Tap(Roof,514,-.28,.21,79.);
        static_assert(RoofMs+1200<6*BeatMs);
        for (size_t I=0;I<Roof.size();++I)
        {
            auto& S=Out[RoofMs*96+I];
            S=MixPcm(S,Roof[I]);
        }
        break;
    }
    default:break;
    }
    return Out;
}
}
