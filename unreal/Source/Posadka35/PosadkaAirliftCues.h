// №69. Чужих записей в машине нет. Сходку и эфир вспоминают пассажир и водитель.
#pragma once
namespace PosadkaAirlift
{
inline constexpr double Seconds=2.4;
enum class Voice {None,Utug,Bpanchik};
struct Word {Voice Actor;const char* Id;const char* Text;bool Silent=false;};
inline constexpr Word Sheet[]={
    {Voice::Bpanchik,"m69_roof","Крыша-то цела, брат?"},
    {Voice::Bpanchik,"m69_call","Царь взял трубку?"},
    {Voice::Bpanchik,"m69_bell","Я этот звон помню."},
    {Voice::Bpanchik,"m69_gate","Кто там бил в ворота?"},
    {Voice::Utug,"m69_getin","Залезай, двоюродный."},
    {Voice::Bpanchik,"m69_seat","В Сосны. Ремень заело."},
    {Voice::Bpanchik,"m69_debt","За кронштейн спасибо."},
    {Voice::Bpanchik,"m69_prize","Кубок за спиной гремит."},
    {Voice::Bpanchik,"m69_shop","Маме бокс вернём к утру."},
    {Voice::Utug,"m69_family","А почему двоюродный?"},
    {Voice::Bpanchik,"m69_cousin","Родных бы ты не бросил."},
    {Voice::Bpanchik,"m69_show","Нам два на показ."},
    {Voice::Utug,"m69_stub","А это что за талон?"},
    {Voice::Bpanchik,"m69_cash","Деньги Низкого таза."},
    {Voice::Utug,"m69_air","Самолётом? Через нас?"},
    {Voice::Utug,"m69_slip","Съехала копирка."},
    {Voice::Utug,"m69_stamp","Номер рейса проступил."},
    {Voice::Utug,"m69_blank","Бланк забрали обратно."},
    {Voice::Bpanchik,"m69_hands","У тебя руки трясутся."},
    {Voice::Utug,"m69_paper","Вот копия. Прячь."},
    {Voice::Utug,"m69_word","Придётся верить на слово."},
    {Voice::Utug,"m69_warn","Антон кинет Низкого."},
    {Voice::Bpanchik,"m69_ask","А Царь об этом знает?"},
    {Voice::Utug,"m69_yes","Ещё до сходки сказал."},
    {Voice::Utug,"m69_no","Ты первый. Помоги мне."},
    {Voice::Bpanchik,"m69_rent","ДК оплачу. Зови своих."},
    {Voice::Bpanchik,"m69_club","Зови народ к вам в клуб."},
    {Voice::Utug,"m69_pocket","Талон я сам передам."},
    {Voice::Utug,"m69_wind","От винта сквозит."},
    {Voice::Bpanchik,"m69_fear","Ты ж летать не боишься."},
    {Voice::Utug,"m69_people","Тут люди. Дети придут."},
    {Voice::Bpanchik,"m69_off","Может, свернём показ?"},
    {Voice::Utug,"m69_together","Мы с Царём решим."},
    {Voice::Utug,"m69_later","Сперва Царю наберу."}
};
inline constexpr Word Quiet{Voice::None,"","",true};
inline constexpr Word Punch{Voice::None,"","Щёлкнул перфоратор",true};
inline constexpr Word Paper{Voice::None,"","Окошко закрылось",true};
}
