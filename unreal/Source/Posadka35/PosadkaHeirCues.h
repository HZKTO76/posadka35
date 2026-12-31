// №65 «Наследник». Ключи записи общие для всех вариантов диска.
#pragma once
namespace PosadkaHeir
{
inline constexpr double Seconds=2.4;
enum class Voice {None,Tsarev,Utug,Roma,Anton};
struct Word {Voice Actor;const char* Id;const char* Text;bool Silent=false;};
inline constexpr Word Sheet[]={
    {Voice::Tsarev,"m65_old","Ром, это диск из отеля."},
    {Voice::Tsarev,"m65_laugh","Вырезал смех. Узнаёшь?"},
    {Voice::Tsarev,"m65_hotel","Там Виктория. Слушай."},
    {Voice::Tsarev,"m65_marks","Лиц нет. Время в углу."},
    {Voice::Roma,"m65_back","Стой. Верни на секунду."},
    {Voice::Tsarev,"m65_before","До смеха? Там же тихо."},
    {Voice::Roma,"m65_miss","Раньше. Дай вдох поймать."},
    {Voice::Roma,"m65_name","Вон как вдохнул. Гоша."},
    {Voice::Tsarev,"m65_fleet","Наследник пароходства?"},
    {Voice::Roma,"m65_order","Он заказал вечер Сани."},
    {Voice::Utug,"m65_rent","И за ДК обещал заплатить."},
    {Voice::Tsarev,"m65_sound","Тебе звук. Видео у нас."},
    {Voice::Roma,"m65_ears","Свои послушают. Узнают."},
    {Voice::Tsarev,"m65_keep","Заберу. Тебя не впутаю."},
    {Voice::Roma,"m65_nameonly","Помни, кто заказал зал."},
    {Voice::Tsarev,"m65_match","Сошлось. Вот копия."},
    {Voice::Roma,"m65_second","Вдох до смеха сохраню."},
    {Voice::Utug,"m65_phone","Антох? Бокс же закрыт."},
    {Voice::Anton,"m65_alone","Я в боксе. Приезжай один."},
    {Voice::Utug,"m65_keys","Царь, ключи. Я на час."},
};
}
