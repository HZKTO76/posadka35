// №66 «Старые счёты». Мастерская Антона, стерео PCM16 LR, 48 кГц.
#pragma once
#include "PosadkaScoreRun.h"
#include "PosadkaContractSound.h"
#include "PosadkaCafeStart.h"

namespace PosadkaScore::Foley
{
inline constexpr int BeatMs=int(Seconds*1000.+.5);
static_assert(BeatMs==2400);
inline int SpanMs(const Take& V){return V.Parts()*BeatMs;}

namespace Detail
{
namespace Workshop=PosadkaContract::Foley::Detail;
namespace Cafe=PosadkaCafe::WindowSound;
using Cafe::Air;
using Cafe::Ms;
using Cafe::Noise;
using Cafe::Pcm;
using Cafe::Place;
using Cafe::Rate;
using Cafe::Soft;
using Cafe::Tau;
using Workshop::Tap;
using Workshop::Rustle;

// За воротами падают обороты Читырки. Слышна последняя секунда
// работы мотора из пролога, высокие частоты задерживает обшивка.
inline void Outside(Pcm& Out)
{
    const auto Engine=PosadkaCafe::Running();
    Place(Out,16,1000,-.83,[&Engine,Wall=0.](int N) mutable
    {
        Wall+=.072*(Engine[2*(N+300*Ms)]-Wall);
        return .61*Wall*Soft(N,38*Ms)*Soft(1000*Ms-N,804*Ms);
    });
}

// Под дрожащей решёткой переноски гудит дроссель. На шве слышен
// короткий треск контакта, пока блик оказывается в центре кадра.
inline void Lamp(Pcm& Out,int At,int Span,double Side,double Gain)
{
    Place(Out,At,Span,Side,[=,Arc=Air{}](int N) mutable
    {
        const double A=Tau*100.*N/Rate;
        const double Line=std::sin(A);
        const double Spark=std::max(0.,Line-.68)*Arc.Band(Noise(N+At*17),.09,.77);
        const double Power=Soft(N,36*Ms)*Soft(Span*Ms-N,72*Ms);
        return Gain*Power*(1330.*Line+570.*std::sin(2.*A+.42)+410.*std::sin(7.*A)+8900.*Spark);
    });
}

inline Pcm Inspect(const Take& V)
{
    static const auto Normal=[]()
    {
        auto Out=Workshop::Box(PosadkaContract::Phase::Stamp,2*BeatMs);
        Tap(Out,73,.85,.39,771.);
        Rustle(Out,192,587,.79,.63);
        Lamp(Out,561,417,.71,.47);
        Rustle(Out,1208,726,.37,.59);
        Lamp(Out,BeatMs-195,428,.04,1.);
        Tap(Out,BeatMs,.01,.38,1029.,true);
        return Out;
    }();
    auto Out=Normal;
    if (V.Hit)
    {
        const int At=std::isfinite(V.Lock) && V.Lock>=0. ?
            int(std::lround(std::min(2.8,V.Lock)*1000.)):BeatMs;
        Tap(Out,At+19,.09,.54,247.,true);
        Rustle(Out,At+216,504,.39,.68);
        Lamp(Out,At+512,286,.65,.52);
        Tap(Out,At+944,.75,.38,143.);
    }
    return Out;
}

// Проводной гудок слышен со стороны телефона, помехи только в ответах Царёва.
inline void Connect(Pcm& Out)
{
    Tap(Out,45,.64,.27,595.);
    Place(Out,153,345,.67,[](int N)
    {
        return 1450.*std::sin(Tau*425.*N/Rate)*Soft(N,18*Ms)*Soft(345*Ms-N,24*Ms);
    });
    Tap(Out,517,.65,.28,373.);
    for (int At:{BeatMs,3*BeatMs})
        Place(Out,At,BeatMs-31,.67,[At,Line=Air{}](int N) mutable
        {
            return 741.*Line.Band(Noise(N+At),.067,.47)*Soft(N,27*Ms)*Soft((BeatMs-31)*Ms-N,48*Ms);
        });
}
}

inline std::vector<int16_t> Sound(const Take& V)
{
    using namespace Detail;
    using Old=PosadkaContract::Phase;
    const int Span=SpanMs(V);
    if (!Span) return {};
    if (V.Now==Phase::Sweep) return Inspect(V);
    // Тот же бокс, что в №49. Вытяжка справа, дорога за воротами слева.
    const auto Room=V.Now==Phase::Entry ? Old::Entry:V.Now==Phase::Pass ? Old::Read:
        V.Now==Phase::Miss ? Old::Miss:V.Now==Phase::Joint ? Old::Case:
        V.Now==Phase::Plan ? Old::Seal:Old::Answer;
    auto Out=Workshop::Box(Room,Span);
    switch (V.Now)
    {
    case Phase::Entry:
        Outside(Out);
        Workshop::Shoes(Out,1234,-.48,.52);
        Workshop::Creak(Out,BeatMs+1356,314,-.71,.61,false);
        Workshop::Clunk(Out,BeatMs+1642,-.74,.47,true);
        Tap(Out,3*BeatMs+1268,.33,.36,137.,true);
        break;
    case Phase::Pass:
        Workshop::Letter(Out,117,554,-.56,.81);
        Tap(Out,748,-.52,.38,367.);
        Rustle(Out,BeatMs+79,427,-.43,.66);
        Tap(Out,2*BeatMs+785,-.58,.31,203.);
        break;
    case Phase::Miss:
        Lamp(Out,53,172,.76,.51);
        Tap(Out,273,.72,.37,631.);
        Rustle(Out,803,511,.53,.79);
        break;
    case Phase::Joint:
        Tap(Out,217,.02,.45,212.,true);
        Rustle(Out,879,384,.08,.57);
        Tap(Out,BeatMs+714,.13,.29,182.,true);
        break;
    case Phase::Plan:
        Rustle(Out,515,769,.53,.68);
        Tap(Out,2*BeatMs+411,.48,.38,111.);
        Rustle(Out,3*BeatMs+1203,617,.68,.61);
        break;
    case Phase::Answer:
        if (V.Pick==1) Connect(Out);
        if (V.Pick==2)
        {
            Rustle(Out,65,301,.53,.66);
            Tap(Out,384,.64,.55,104.);
            Tap(Out,420,.67,.22,132.);
            for (int I:{0,1,2}) Tap(Out,3*BeatMs+436+I*49,.37-I*.18,.25,1048.+I*439.,true);
        }
        break;
    default:break;
    }
    return Out;
}

// При фиксации блика новая очередь начинается с текущего отсчёта.
// Первые 8 мс перекрываются с затуханием предыдущей очереди в UE.
inline void Resume(std::vector<int16_t>& Track,const Take& V)
{
    if (V.Now!=Phase::Sweep || !V.Hit || !std::isfinite(V.T)) return;
    const auto Offset=std::min(Track.size(),2*size_t(std::llround(std::clamp(V.T,0.,2.*Seconds)*48000.)));
    if (!Offset) return;
    Track.erase(Track.begin(),Track.begin()+Offset);
    constexpr int Fade=8*48;
    for (int I=0;I<std::min(Fade,int(Track.size()/2));++I)
        for (int Ch:{0,1}) Track[2*I+Ch]=int16_t(int(Track[2*I+Ch])*I/Fade);
}
}
