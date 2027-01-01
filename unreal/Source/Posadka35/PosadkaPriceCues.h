// №84. Цена поручения. Один слот — три секунды с запасом на паузу.
#pragma once
namespace PosadkaPrice
{
inline constexpr double Seconds=3.,ListenSeconds=5.4;
enum class Voice {None,Utug,Tsarev,Batya,Gosha};
enum class Phase {Idle,Entry,Choice,Source,Listen,After,Review};
struct Word {Voice Actor;const char* Id;const char* Text;bool Silent=false;};
inline constexpr Word Quiet{Voice::None,"","",true};
inline constexpr Word Sheet[]={
    {Voice::Tsarev,"m84_alone","Утюг, ты тоже это слышал?"},
    {Voice::Utug,"m84_cover","Царь, он всё на нас повесил."},
    {Voice::Utug,"m84_safe","Диск у тебя. Я достал телефон."},
    {Voice::Tsarev,"m84_ten","За что те десять тысяч, Бать?"},
    {Voice::Batya,"m84_out","Я хотел от Гоши уйти."},
    {Voice::Batya,"m84_bag","Пусть ищут тех, кто взял сумку."},
    {Voice::Utug,"m84_ward","Я его из больницы на себе тащил."},
    {Voice::Tsarev,"m84_home","Ты знал, что к нам домой придут?"},
    {Voice::Tsarev,"m84_say","На запись, Бать. Кто нас нанял?"},
    {Voice::Utug,"m84_rec","Пишу. Как тогда, на кухне."},
    {Voice::Batya,"m84_hired","Я нанял. Они о краже не знали."},
    {Voice::Tsarev,"m84_raw","Один дубль. Оставь как есть."},
    {Voice::Tsarev,"m84_go","Не отвечай. Дверь за тобой."},
    {Voice::Utug,"m84_let","Царь, ты его вот так отпустишь?"},
    {Voice::Batya,"m84_sorry","Я думал, вы успеете уехать."},
    {Voice::Tsarev,"m84_enough","Хватит. Мы уже раз уехали."},
    {Voice::Utug,"m84_port","Причал на связи. Нас слышно."},
    {Voice::Utug,"m84_off","Отбой. Тут только мы."},
    {Voice::Gosha,"m84_bargain","Сделаешь дело, спишу твой долг."},
    {Voice::Tsarev,"m84_both","Мой? Утюг из-за меня здесь."},
    {Voice::Tsarev,"m84_repeat","За двоих. Скажи при нём."},
    {Voice::Gosha,"m84_witness","На причале слышат? За обоих."},
    {Voice::Gosha,"m84_quiet","Ладно. За обоих. По рукам?"},
    {Voice::Utug,"m84_keep","Этот кусок я точно не вырежу."},
    {Voice::Tsarev,"m84_remember","Запомни, как он это сказал."}
};

inline constexpr Word Cue(Phase P,int Slot,int Signal,int Pick,bool Matched)
{
    if (Slot<0 || Signal<0 || Signal>2) return Quiet;
    if (P==Phase::Entry && Slot<6) return Sheet[Slot ? Slot+2:Signal];
    if (Pick!=1 && Pick!=2) return Quiet;
    if (P==Phase::Source && Slot<4) return Sheet[8+4*(Pick-1)+Slot];
    if (P==Phase::After && Slot<6)
    {
        const int Answer[]={Matched ? 16:17,18,19,20,Matched ? 21:22,Pick==1 ? 23:24};
        return Sheet[Answer[Slot]];
    }
    return Quiet;
}
}
