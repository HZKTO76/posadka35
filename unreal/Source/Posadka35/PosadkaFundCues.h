// №59 «Общак». Одно окно длится 2,4 с. Рома говорит из динамика.
#pragma once
namespace PosadkaFund
{
enum class Voice { None,Tsarev,Utug,Roma };
struct Word { Voice Actor;const char* Id;const char* Text; };
inline constexpr Word Sheet[]={
    {Voice::Roma,"m59_lenin","Утюг, ты нас во дворе выручил."},
    {Voice::Roma,"m59_kalinin","Пока петляли, я узнал. Клуб продают."},
    {Voice::Utug,"m59_count","Рома свою забрал. Пересчитаем?"},
    {Voice::Tsarev,"m59_home","Два ляма. И мы с тобой свободны."},
    {Voice::Utug,"m59_question","А где мы тогда играть будем?"},
    {Voice::Tsarev,"m59_anton","За Антона вычли сотню. Я его бросил."},
    {Voice::Tsarev,"m59_bag","У двери потеряли полтинник."},
    {Voice::Tsarev,"m59_bus","Полтинник ушёл за простой."},
    {Voice::Tsarev,"m59_whole","Всё на месте. До последней пачки."},
    {Voice::Utug,"m59_wait","Ты меня дождался. А он там один."},
    {Voice::Utug,"m59_money","Тогда первым делом спрячь на двоих."},
    {Voice::Utug,"m59_key","Помнишь, где ты первый куплет читал?"},
    {Voice::Tsarev,"m59_hall","Под лестницей. В зал не пустили."},
    {Voice::Tsarev,"m59_keep","Убираю всё. Нам ещё уезжать."},
    {Voice::Utug,"m59_demo","А демку куда? Опять под лестницу?"},
    {Voice::Tsarev,"m59_duo","У нас есть гараж и два микрофона."},
    {Voice::Tsarev,"m59_buy","Берём клуб. Все шестьсот с нас."},
    {Voice::Utug,"m59_stage","А на сцену денег нет. Держитесь?"},
    {Voice::Tsarev,"m59_weld","Стойку держи. Сцену сами сварим."},
    {Voice::Tsarev,"m59_share","Со сходки собрали четыреста пятьдесят."},
    {Voice::Utug,"m59_board","Ребята просят вечер по пятницам."},
    {Voice::Tsarev,"m59_bpan","Пиши. По пятницам весь зал БПАНу."},
    {Voice::Utug,"m59_enough","Хватит, даже если уедем завтра."},
    {Voice::Tsarev,"m59_both","Только вместе. Слышишь?"},
    {Voice::Utug,"m59_short","До двух не дотянули, Царь."},
    {Voice::Tsarev,"m59_plan","Доберём. Твою долю не трону."},
    {Voice::Utug,"m59_bill","На афише чьё имя первым?"},
    {Voice::Tsarev,"m59_equal","Пиши через плюс. В одну строчку."}
};
}
