// №85. Барская милость. Один слот — три секунды с запасом на паузу.
#pragma once
namespace PosadkaGrace
{
inline constexpr double Seconds=3.,ListenSeconds=5.4;
enum class Voice {None,Utug,Tsarev,Batya,Gosha};
enum class Phase {Idle,Entry,Choice,Source,Listen,After,Review};
struct Word {Voice Actor;const char* Id;const char* Text;bool Silent=false;};
inline constexpr Word Quiet{Voice::None,"","",true};
inline constexpr Word Sheet[]={
    {Voice::Utug,"m85_walk","Батя ушёл. Слово против слова."},
    {Voice::Utug,"m85_rec","Батя у нас на записи. А Гоша?"},
    {Voice::Utug,"m85_quay","Батя ушёл. Причал нас слышал."},
    {Voice::Utug,"m85_both","Есть запись Бати и свидетель."},
    {Voice::Tsarev,"m85_mayor","Так мэра ты на крючке держал?"},
    {Voice::Gosha,"m85_blackmail","Я его шантажировал. И что?"},
    {Voice::Gosha,"m85_seized","Речная охрана взяла мой кокаин."},
    {Voice::Gosha,"m85_return","Вернёшь его, я сниму розыск."},
    {Voice::Tsarev,"m85_debt","Долг ты уже списал. Нам обоим."},
    {Voice::Tsarev,"m85_phone","Кому ты звонил, пока мы ехали?"},
    {Voice::Gosha,"m85_fan","А ты у нас фанат моих звонков?"},
    {Voice::Utug,"m85_line","Царь, смотри. Он пишет с линии."},
    {Voice::Tsarev,"m85_stop","Лови метку. Я нажму на стоп."},
    {Voice::Tsarev,"m85_cut","Утюг, где он склеил плёнку?"},
    {Voice::Utug,"m85_mix","Как в нашем мешапе. Перед битом."},
    {Voice::Gosha,"m85_concert","Вы мне ещё тут концерт дайте."},
    {Voice::Utug,"m85_yellow","Царь, на жёлтой тормози."},
    {Voice::Gosha,"m85_tape","Диск мне. Утюга оставьте здесь."},
    {Voice::Utug,"m85_miss","Проскочили. Дальше лента пустая."},
    {Voice::Tsarev,"m85_stay","Зачем тебе мой друг без меня?"},
    {Voice::Tsarev,"m85_whose","Кого ты снимешь с розыска?"},
    {Voice::Gosha,"m85_wait","Кто-то же должен ждать у меня."},
    {Voice::Gosha,"m85_you","Ты вернёшь груз. Тебя и сниму."},
    {Voice::Tsarev,"m85_say","Смотри ему в глаза. И повтори."},
    {Voice::Gosha,"m85_terms","Вернёте груз, сниму вас обоих."},
    {Voice::Utug,"m85_roof","Слышал? На крыше кто-то есть."}
};

inline constexpr Word Cue(Phase P,int Slot,int Signal,int Pick,bool Matched)
{
    if (Slot<0 || Signal<0 || Signal>3) return Quiet;
    if (P==Phase::Entry && Slot<6) return Sheet[Slot ? Slot+3:Signal];
    if (Pick!=1 && Pick!=2) return Quiet;
    if (P==Phase::Source && Slot<4) return Sheet[9+4*(Pick-1)+Slot];
    if (P==Phase::After && Slot<6)
    {
        const int Answer[]={Matched ? 17:18,Matched ? 19:20,Matched ? 21:22,23,24,25};
        return Sheet[Answer[Slot]];
    }
    return Quiet;
}
}
