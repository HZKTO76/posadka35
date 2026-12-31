// №67 «Ниже некуда». Мотор, воздух и два стука воспроизводит игра.
#pragma once
namespace PosadkaMeet
{
inline constexpr double Seconds=2.4;
enum class Voice {None,Utug,Bpanchik,Engineer};
struct Word {Voice Actor;const char* Id;const char* Text;bool Silent=false;};
inline constexpr Word Sheet[]={
    {Voice::Utug,"m67_told","Царь, увидишь в эфире."},
    {Voice::Utug,"m67_quiet","Антону слово дал. Тихо."},
    {Voice::Engineer,"m67_line","Читырка! К жёлтой черте."},
    {Voice::Bpanchik,"m67_meter","Мерь от кромки порога."},
    {Voice::Engineer,"m67_rule","Ниже риски — незачёт."},
    {Voice::Engineer,"m67_high","Высоко. Страви ещё."},
    {Voice::Engineer,"m67_low","Ниже риски. Качни."},
    {Voice::Engineer,"m67_moving","Стой. Дай ей осесть."},
    {Voice::Engineer,"m67_clean","Чисто! Утюг впереди."},
    {Voice::Bpanchik,"m67_help","С подсказкой, но первый."},
    {Voice::Utug,"m67_skip","Снимай меня с замера."},
    {Voice::Bpanchik,"m67_crack","У них кронштейн лопнул!"},
    {Voice::Engineer,"m67_lift","Мама дала подъёмник."},
    {Voice::Engineer,"m67_stock","У кого есть запасной?"},
    {Voice::Utug,"m67_spare","В багажнике мой. Бери."},
    {Voice::Bpanchik,"m67_lose","Ты же так отдашь приз."},
    {Voice::Utug,"m67_reply","Пусть закончат показ."},
    {Voice::Utug,"m67_win","На кубке пиши «БПАН»."},
    {Voice::Engineer,"m67_cup","Кубок за Читыркой!"},
    {Voice::Utug,"m67_thanks","Мы с Царём её собрали."},
    {Voice::Utug,"m67_gate","В бокс Мамы. Я с вами."},
    {Voice::Bpanchik,"m67_sign","Два раза по воротам."},
    {Voice::Engineer,"m67_back","Успели. Давайте в ряд!"},
    {Voice::Engineer,"m67_who","Ты чей вообще, Утюг?"},
    {Voice::Bpanchik,"m67_cousin","Мой брат. Двоюродный."},
    {Voice::Engineer,"m67_join","Таз сказал, ты с нами."},
    {Voice::Utug,"m67_stream","А вы эфир выключили?"},
};
}
