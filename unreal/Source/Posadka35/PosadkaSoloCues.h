// №63. Оригинальный текст Царёва и Утюга, по 2,4 секунды на фразу.
#pragma once
namespace PosadkaSolo
{
inline constexpr double Seconds=2.4;
enum class Voice {None,Tsarev,Utug,Victoria};
struct Word {Voice Actor;const char* Id;const char* Text;bool Silent=false;};
inline constexpr Word Sheet[]={
    {Voice::Tsarev,"m63_faces","Лёха во втором ряду. Вчера заплатил."},
    {Voice::Utug,"m63_stub","Номер читается. Касса ждёт отмашки."},
    {Voice::Utug,"m63_late","Поздно я сказал. Кассу уже закрыли."},
    {Voice::Utug,"m63_ink","Знаю, обещал. Номер весь в краске."},
    {Voice::Utug,"m63_empty","Царь, вчера и сцены-то не было."},
    {Voice::Tsarev,"m63_eyes","А мне сейчас ему в глаза смотреть."},
    {Voice::Tsarev,"m63_charge","Сто тысяч в гараж. Играем за билет."},
    {Voice::Utug,"m63_twice","Лёха второй раз за тебя платит."},
    {Voice::Tsarev,"m63_free","Откройте двери. За вход не берём."},
    {Voice::Utug,"m63_debt","А вчерашний долг на нас с тобой."},
    {Voice::Tsarev,"m63_refund","Вот номер. Верните всем до копейки."},
    {Voice::Utug,"m63_lift","Лёха билет над головой поднял!"},
    {Voice::Utug,"m63_knock","Два стука. Как в четыреста третьем."},
    {Voice::Utug,"m63_sign","Я кивну. Отвечай вместе с залом."},
    {Voice::Utug,"m63_guide","Смотри на меня. Я возьму вторую."},
    {Voice::Tsarev,"m63_promise","Середина твоя. Закончим вместе."},
    {Voice::Tsarev,"m63_decide","На второй решу, кому читать."},
    {Voice::Utug,"m63_early","Царь, дай им сначала хлопнуть."},
    {Voice::Utug,"m63_middle","Я за куплетом. Ты меня слышишь?"},
    {Voice::Tsarev,"m63_last","Чуть раньше зала. Давай ещё раз."},
    {Voice::Tsarev,"m63_yard","Я во дворе писал, как вырвусь в свет."},
    {Voice::Utug,"m63_cable","Я из окна тянул ему удлинитель."},
    {Voice::Tsarev,"m63_line","Я написал про нас. На сцене кто?"},
    {Voice::Utug,"m63_name","Утюг. И мой лучший друг Царёв!"},
    {Voice::Tsarev,"m63_solo","Я во дворе писал, как стану первым."},
    {Voice::Tsarev,"m63_wire","Всё сам. И звук, и свет, и провода."},
    {Voice::Utug,"m63_remember","А кто тебе мотал их до рассвета?"},
    {Voice::Tsarev,"m63_silence","Вот тут я строчку пропущу."},
    {Voice::Tsarev,"m63_both","Слышишь? Твоё имя громче моего."},
    {Voice::Tsarev,"m63_wait","Утюг, останься. Я не договорил."},
    {Voice::Victoria,"m63_ready","Царёв, запись готова. Я в кинозале."},
    {Voice::Victoria,"m63_listen","Диск у меня. Послушай, кто снимал."},
};
}
