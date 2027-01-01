// №76. На двух дорожках показа остались ключи и гул мотора.
// Фрагменты с голосом Бпанчика в гараже не воспроизводятся.
#pragma once

namespace PosadkaSilence
{
inline constexpr double Seconds=2.8;
enum class Voice {None,Utug,Tsarev};
enum class Phase {Idle,Entry,Listen,Quiet,Choice,After,Review};
struct Word {Voice Actor;const char* Id;const char* Text;bool Silent=false;};
inline constexpr Word Quiet{Voice::None,"","",true};
inline constexpr Word Chime{Voice::None,"","В наушниках коротко звякнули ключи",true};
inline constexpr Word Unplug{Voice::None,"","Утюг выдернул шнур. Колонки стихли",true};
inline constexpr Word Motors{Voice::None,"","По гаражному ряду стихают моторы",true};
inline constexpr Word Sheet[]={
    {Voice::Utug,"m76_sleeve","Царь, помоги. Рукав заело."},
    {Voice::Utug,"m76_ear","Держи. Тебе левое ухо."},
    {Voice::Tsarev,"m76_rope","С троса капает… А, ключи."},
    {Voice::Tsarev,"m76_show","С показа. Ключи и мотор."},
    {Voice::Utug,"m76_fader","Ключи оставь. Убери мотор."},
    {Voice::Tsarev,"m76_third","Он всегда вступал на третий."},
    {Voice::Utug,"m76_ask","Царь, давай минуту тишины."},
    {Voice::Utug,"m76_dad","Минута тишины. Потом к отцу."},
    {Voice::Tsarev,"m76_home","Я отдал запись его маме."},
    {Voice::Utug,"m76_answer","И что она сказала?"},
    {Voice::Tsarev,"m76_keep","«Оставь его голос, сынок»."},
    {Voice::Utug,"m76_keep_keys","И с ключами. Как он любил."},
    {Voice::Tsarev,"m76_stop","Стой. Отец просит выключить."},
    {Voice::Tsarev,"m76_row","Я думал, весь ряд его ждёт."},
    {Voice::Utug,"m76_son","Я тоже. Но он их сын."},
    {Voice::Utug,"m76_phone","На телефоне дубль с пробы."},
    {Voice::Tsarev,"m76_car","Тот, про первую машину?"},
    {Voice::Utug,"m76_number","Отец сам начитает номер."},
    {Voice::Tsarev,"m76_last","Ему и оставим конец трека."},
    {Voice::Tsarev,"m76_alone","Отцу сказал, что он не гнал."},
    {Voice::Utug,"m76_reply","А он что?"},
    {Voice::Tsarev,"m76_know","«Я знаю». И заглушил мотор."}
};

inline constexpr Word Cue(Phase P,int I,bool Hurt,bool Towed,bool LastCall,bool Mechanic,bool Family,int Pick)
{
    if (I<0 || I>3) return Quiet;
    switch (P)
    {
    case Phase::Entry:
        if (I==0) return Sheet[Hurt ? 0:1];
        if (I==1) return Sheet[Towed ? 2:3];
        return I==2 ? Sheet[4]:Quiet;
    case Phase::Quiet:
        if (I==0) return Chime;
        if (I==1) return Sheet[5];
        return I==2 ? Sheet[LastCall ? 7:6]:Quiet;
    case Phase::After:
        if (Pick==1) return Sheet[8+I];
        if (Pick==2) return I==1 ? Unplug:Sheet[I ? 11+I:12];
        if (Pick==3 && Family && Mechanic) return Sheet[15+I];
        if (Pick==3 && LastCall && !Family) return I==3 ? Motors:Sheet[19+I];
        return Quiet;
    default:return Quiet;
    }
}
}
