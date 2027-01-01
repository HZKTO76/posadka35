// №77. За дверью «Севера» торг уже идёт. Момент звонка меняет то,
// что Антон успеет передать, но Вика уже выдала его капитану.
#pragma once

namespace PosadkaLot
{
inline constexpr double Seconds=2.8;
enum class Voice {None,Utug,Tsarev,Vika,Anton};
enum class Phase {Idle,Entry,Buzz,Reveal,Choice,After,Review};
struct Word {Voice Actor;const char* Id;const char* Text;bool Silent=false;};
inline constexpr Word Quiet{Voice::None,"","",true};
inline constexpr Word Vibrate{Voice::None,"","Телефон Царёва вибрирует",true};
inline constexpr Word Broken{Voice::None,"","Связь с Антоном оборвалась",true};
inline constexpr Word Lost{Voice::None,"","Короткие гудки. Ответа нет",true};
inline constexpr Word Sheet[]={
    {Voice::Utug,"m77_wire","Прости, что шнур выдернул."},
    {Voice::Utug,"m77_number","Отец прочёл номер без дублей."},
    {Voice::Utug,"m77_hush","Весь ряд притих. Слышал?"},
    {Voice::Tsarev,"m77_north","Тише. Там Вика."},
    {Voice::Vika,"m77_bid","Диск тому, кто больше даст."},
    {Voice::Vika,"m77_raise","У тебя минута. Поднимай цену."},
    {Voice::Vika,"m77_door","Кто-то за дверью. Быстрее!"},
    {Voice::Vika,"m77_sold","Антона я уже сдала Вите."},
    {Voice::Utug,"m77_heard","Царь, ты слышал? Капитану."},
    {Voice::Utug,"m77_steps","К двери идут. Звони ему!"},
    {Voice::Tsarev,"m77_run","Антон, беги! Витя знает."},
    {Voice::Anton,"m77_close","Поздно, Царь. Они у двери."},
    {Voice::Anton,"m77_count","В студии… считалку оставлю…"},
    {Voice::Utug,"m77_name","Антон? Да ответь же!"},
    {Voice::Vika,"m77_price","Антона — Вите. Диск тебе?"},
    {Voice::Vika,"m77_leave","Куда ты? Стой! А диск?"},
    {Voice::Utug,"m77_tape","Про Витю записал. Вот."},
    {Voice::Utug,"m77_buyer","Спугнули мы его, Царь."},
    {Voice::Tsarev,"m77_call","Дай сюда. Я сам наберу."},
    {Voice::Tsarev,"m77_late","Я же мог сразу позвонить."}
};

inline constexpr Word Cue(Phase P,int I,bool Public,bool Family,bool Muted,int Pick)
{
    if (I<0 || I>4) return Quiet;
    switch (P)
    {
    case Phase::Entry:
        if (!I) return Sheet[Public ? 0:Family ? 1:2];
        return I<3 ? Sheet[2+I]:Quiet;
    case Phase::Buzz:return !I ? Vibrate:Quiet;
    case Phase::Reveal:
        if (!I) return Sheet[Muted ? 5:6];
        if (I==1) return Sheet[7];
        return I==2 ? Sheet[Muted ? 8:9]:Quiet;
    case Phase::After:
        if (Pick==1) return I==3 ? Broken:Sheet[I==4 ? 13:10+I];
        if (Pick!=2) return Quiet;
        if (I<2) return Sheet[(Muted ? 14:15)+2*I];
        return I==3 ? Lost:Sheet[I==2 ? 18:19];
    default:return Quiet;
    }
}
}
