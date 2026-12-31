// №62. Вика на громкой связи, Утюг проверяет бумаги. 2,4 с на строку.
#pragma once

namespace PosadkaTour
{
inline constexpr double Seconds=2.4;
enum class Voice {None,Tsarev,Utug,Vika};
struct Word {Voice Actor;const char* Id;const char* Text;bool Silent=false;};
inline constexpr Word Sheet[]={
    {Voice::Vika,"m62_sign","Соколов, подпиши за тур. И завтрак ваш."},
    {Voice::Tsarev,"m62_yard","Глянь, Бпанчик весь двор привёл!"},
    {Voice::Tsarev,"m62_chrome","Смотри, пацаны у Тройки фоткаются."},
    {Voice::Utug,"m62_read","Царь, закажи нам чай. Я прочту."},
    {Voice::Utug,"m62_bill","Семнадцатое мая. В восемь. Наш ДК."},
    {Voice::Vika,"m62_full","Вчера был полный зал. А что?"},
    {Voice::Vika,"m62_seats","Двести сорок мест. Всё выкупили."},
    {Voice::Utug,"m62_gate","А на входе пробили… Ноль?"},
    {Voice::Utug,"m62_wave","Стоп. За рукой Бпанчика, на стене."},
    {Voice::Utug,"m62_glint","На хроме Тройки. Прямо над фарой."},
    {Voice::Utug,"m62_yesterday","Афиша за вчера. И наша съёмка."},
    {Voice::Utug,"m62_retry","Погоди, это я не туда глянул."},
    {Voice::Utug,"m62_empty","Ноль на входе. Где ты зал нашла?"},
    {Voice::Vika,"m62_money","Антону нужна чистая выручка."},
    {Voice::Utug,"m62_fans","А ребята за что платили? За воздух?"},
    {Voice::Utug,"m62_warn","Царь, твоим именем деньги моют."},
    {Voice::Tsarev,"m62_door","А вон Лёха с билетом. Как я выйду?"},
    {Voice::Utug,"m62_side","Как всегда. Я рядом."},
    {Voice::Utug,"m62_alone","Вик, давай без Царя. Кто выкупил?"},
    {Voice::Vika,"m62_print","Там внизу подпись. Поставь печать."},
    {Voice::Utug,"m62_copy","Тогда второй экземпляр мне."},
    {Voice::Utug,"m62_show","Царь, сличи дату. Вот наш третий кадр."},
    {Voice::Tsarev,"m62_ledger","Вика, мы оба ждём отчёт. Сейчас."},
    {Voice::Vika,"m62_names","Два покупателя. Воронов и Соколов."},
    {Voice::Utug,"m62_stub","Корешок у меня. Номер читается."},
    {Voice::Tsarev,"m62_payback","С ним касса примет возврат."},
    {Voice::Vika,"m62_late","Без артиста кассу не откроют."},
    {Voice::Utug,"m62_blur","Смазал номер. Касса завернёт."},
    {Voice::Tsarev,"m62_verse","Слышишь? Наш куплет поют под окнами."},
    {Voice::Utug,"m62_listen","Слышу. Теперь ты их послушай."},
    {Voice::Vika,"m62_phone","Ты скажешь ему?"},
    {Voice::Utug,"m62_wait","Пусть сначала выйдет на сцену."},
    {Voice::Tsarev,"m62_buyers","Выходит, мы купили свой же зал."},
    {Voice::Utug,"m62_track","Два покупателя. Два удара в треке."},
    {Voice::Utug,"m62_hotel","За нас. Под именами из отеля."},
};
}
