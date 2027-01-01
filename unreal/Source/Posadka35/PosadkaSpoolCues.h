// №78. Живые голоса в студии, Антон на плёнке, собеседники по громкой связи.
#pragma once

namespace PosadkaSpool
{
inline constexpr double Seconds=2.8;
enum class Voice {None,Utug,Tsarev,Anton,Dyusha,Engineer};
enum class Phase {Idle,Entry,Choice,Source,Listen,After,Review};
struct Word {Voice Actor;const char* Id;const char* Text;bool Silent=false;};
inline constexpr Word Quiet{Voice::None,"","",true};
inline constexpr Word Sheet[]={
    {Voice::Tsarev,"m78_promise","Он сказал, оставит считалку."},
    {Voice::Tsarev,"m78_delay","Я всё ждал, что он ответит."},
    {Voice::Utug,"m78_bside","Он писал на обороте, Царь."},
    {Voice::Tsarev,"m78_our","А с лица — наш первый трек."},

    {Voice::Utug,"m78_turn","Сторону Б. Свети сюда."},
    {Voice::Tsarev,"m78_live","Дюша, дай звук с переезда."},
    {Voice::Utug,"m78_blank","Чистая. Дюша, ты у путей?"},
    {Voice::Utug,"m78_call","Дюш, где Антона видели?"},
    {Voice::Dyusha,"m78_crossing","У переезда. Дам послушать."},
    {Voice::Utug,"m78_stem","Помнишь стук для трека Сани?"},
    {Voice::Engineer,"m78_iso","Левый канал. Там два состава."},

    {Voice::Anton,"m78_rhyme","Раз, два, три. Стрелка, замри."},
    {Voice::Anton,"m78_seven","Семь шагов. В седьмой ищи."},
    {Voice::Dyusha,"m78_debt","Сыграете вечер памяти Сани?"},
    {Voice::Dyusha,"m78_gate","Седьмая будка, за насыпью."},
    {Voice::Engineer,"m78_tail","Убери колёса. Слышишь?"},
    {Voice::Anton,"m78_help","Эй! В седьмой! Я здесь!"},
    {Voice::Utug,"m78_knock","Два по трубе. Он ещё жив."},
    {Voice::Utug,"m78_miss","Седьмая. Я знаю короткую."},
    {Voice::Tsarev,"m78_cover","Дюше скажи, за Саню сыграем."},
    {Voice::Tsarev,"m78_duet","За Саню сыграем вместе."},
    {Voice::Tsarev,"m78_return","Я думал, он забыл тот куплет."},
    {Voice::Utug,"m78_keys","Я веду. Вызывай врача."},
    {Voice::Utug,"m78_ride","Ключи у меня. Пошли, Царь."}
};

inline constexpr Word Cue(Phase P,int I,bool Recorded,bool Caught,int Pick)
{
    if (I<0 || I>=5) return Quiet;
    if (P==Phase::Entry && I<3) return Sheet[I ? 1+I:Recorded ? 0:1];
    if (Pick<1 || Pick>3) return Quiet;
    const bool Tape=Pick==1 && Recorded;
    if (P==Phase::Source && I<2)
    {
        if (Pick==3) return Sheet[9+I];
        if (I) return Sheet[Tape ? 5:8];
        return Sheet[Tape ? 4:Pick==1 ? 6:7];
    }
    if (P!=Phase::After) return Quiet;
    if (I<2) return Sheet[(Tape ? 11:Pick==3 ? 15:13)+I];
    if (I==2) return Sheet[Caught ? 17:18];
    if (I==3) return Sheet[Tape ? 21:Pick==3 ? 20:19];
    return Sheet[Caught ? 22:23];
}
}
