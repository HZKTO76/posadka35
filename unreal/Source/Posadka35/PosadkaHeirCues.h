// №65 «Наследник». Ключи записи общие для всех вариантов диска.
#pragma once
namespace PosadkaHeir
{
inline constexpr double Seconds=2.4;
enum class Voice {None,Tsarev,Utug,Roma,Anton};
struct Word {Voice Actor;const char* Id;const char* Text;bool Silent=false;};
inline constexpr Word Sheet[]={
    {Voice::Tsarev,"m65_old","Ром, это с диска из гостиницы."},
    {Voice::Tsarev,"m65_laugh","Вырезал смех. Узнаёшь?"},
    {Voice::Tsarev,"m65_hotel","На входе Виктория. Дальше слушай."},
    {Voice::Tsarev,"m65_marks","Лица закрыл. Время в углу."},
    {Voice::Roma,"m65_back","Стой. Верни на секунду."},
    {Voice::Tsarev,"m65_before","До смеха? Там же тихо."},
    {Voice::Roma,"m65_miss","Чуть раньше. Дай услышать вдох."},
    {Voice::Roma,"m65_name","Слышишь, как втянул воздух? Гоша."},
    {Voice::Tsarev,"m65_fleet","Наследник пароходства?"},
    {Voice::Roma,"m65_order","Он заказал концерт памяти Сани."},
    {Voice::Utug,"m65_rent","И за аренду ДК обещал заплатить."},
    {Voice::Tsarev,"m65_sound","Держи звук. Видео побудет у нас."},
    {Voice::Roma,"m65_ears","Дам послушать тем, кто его знал."},
    {Voice::Tsarev,"m65_keep","Заберу. Не хочу втягивать тебя."},
    {Voice::Roma,"m65_nameonly","Тогда запомни, кто заказал зал."},
    {Voice::Tsarev,"m65_match","Цифры сходятся. Забирай копию."},
    {Voice::Roma,"m65_second","Сберегу и эту секунду до смеха."},
    {Voice::Utug,"m65_phone","Антоха? Ты ж бокс уже закрыл."},
    {Voice::Anton,"m65_alone","Я в боксе. Приезжай один."},
    {Voice::Utug,"m65_keys","Царь, ключи дай. Я ненадолго."},
};
}
