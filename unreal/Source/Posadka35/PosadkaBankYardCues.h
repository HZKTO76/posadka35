// №53. Субтитры, игровые события и лист актёров используют один текст.
#pragma once

namespace PosadkaBankYard
{
enum class Event {None,Start,MissingSub,MissingKit,Live,Fork,Raise,Bypass,TooLow,Slow,Pass,Call,NoCall,Arrive};
enum class Voice {None,Tsarev,Utug,Kasper};
inline constexpr int DurationMs=2400;
struct Cue
{
    const char* Key;
    Voice Role;
    const char* Text;
};
inline constexpr Cue Say(Event E)
{
    using enum Voice;
    switch (E)
    {
    case Event::Start:return {"m53_bank",Tsarev,"Утюг, вези к банку."};
    case Event::MissingSub:return {"m53_silence",Utug,"Тихо без твоего саба."};
    case Event::MissingKit:return {"m53_father",Tsarev,"Я верну отцовские ключи, брат."};
    case Event::Live:return {"m53_rattle",Utug,"Саб на месте, ключи звенят."};
    case Event::Fork:return {"m53_yard",Tsarev,"Двор перекопали. В объезд?"};
    case Event::Raise:return {"m53_raise",Utug,"Подниму кузов, пройдём."};
    case Event::Bypass:return {"m53_round",Utug,"Ладно, давай в объезд."};
    case Event::TooLow:return {"m53_low",Tsarev,"Низко! Порог зацепишь."};
    case Event::Slow:return {"m53_slow",Tsarev,"Тише, брат, тут ремонт."};
    case Event::Pass:return {"m53_rear",Tsarev,"Всё, задние прошли."};
    case Event::Call:return {"m53_school",Kasper,"У банка школьный автобус!"};
    case Event::NoCall:return {"m53_quiet",Utug,"А Каспер так и не набрал."};
    case Event::Arrive:return {"m53_stop",Tsarev,"Стой здесь, я осмотрюсь."};
    default:return {"",None,""};
    }
}
inline constexpr const char* Who(Event E)
{
    switch (Say(E).Role)
    {
    case Voice::Tsarev:return "ЦАРЁВ";
    case Voice::Utug:return "УТЮГ";
    case Voice::Kasper:return "КАСПЕР";
    default:return "";
    }
}
inline constexpr const char* Line(Event E){return Say(E).Text;}
}
