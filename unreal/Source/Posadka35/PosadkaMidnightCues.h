// №70. Живой разговор друзей. Только Бпанчик на громкой связи.
#pragma once
namespace PosadkaMidnight
{
inline constexpr double Seconds=2.4;
enum class Voice {None,Tsarev,Utug,Bpanchik};
struct Word {Voice Actor;const char* Id;const char* Text;bool Silent=false;};
inline constexpr Word Sheet[]={
    {Voice::Tsarev,"m70_time","Что в «Соснах», брат?"},
    {Voice::Utug,"m70_flight","Талон у меня в кармане."},
    {Voice::Utug,"m70_planes","В «Соснах» уже гудят."},
    {Voice::Tsarev,"m70_know","Бпанчик в курсе плана?"},
    {Voice::Bpanchik,"m70_loud","На громкой я. В курсе."},
    {Voice::Utug,"m70_secret","Нет. И без него страшно."},
    {Voice::Tsarev,"m70_who","Кто там пишет?"},
    {Voice::Utug,"m70_later","Бпанчик. Я после отвечу."},
    {Voice::Utug,"m70_draft","Черновик. Тебе писал."},
    {Voice::Tsarev,"m70_last","Прочти последнюю."},
    {Voice::Utug,"m70_shift","«Я со смены. С дочкой."},
    {Voice::Utug,"m70_view","Ей бы встать повыше»."},
    {Voice::Utug,"m70_ledger","Глянь, что в кассе."},
    {Voice::Tsarev,"m70_rent","Полтинник за ДК."},
    {Voice::Tsarev,"m70_club","Клуб наш. Зал свободен."},
    {Voice::Utug,"m70_sponsor","Бпанчик берёт на себя."},
    {Voice::Utug,"m70_cash","Снимем из общака."},
    {Voice::Utug,"m70_open","Ключи под усилителем."},
    {Voice::Tsarev,"m70_memory","Меня батя на плечах…"},
    {Voice::Utug,"m70_watch","На парад водил. Помню."},
    {Voice::Tsarev,"m70_answer","Я сам ей отвечу."},
    {Voice::Tsarev,"m70_paws","Не могу, у меня лапки."},
    {Voice::Tsarev,"m70_radio","Харовск, это Царь."},
    {Voice::Tsarev,"m70_message","Харовск, скажи своим."},
    {Voice::Tsarev,"m70_hall","Всем в ДК. Вход даром."},
    {Voice::Tsarev,"m70_ours","Сходка у нас в клубе."},
    {Voice::Tsarev,"m70_short","Один трек. И по домам."},
    {Voice::Utug,"m70_chair","Для неё стул поставим?"},
    {Voice::Tsarev,"m70_shoulders","Нет, возьму на плечи."},
    {Voice::Utug,"m70_back","А кто не расслышал?"},
    {Voice::Tsarev,"m70_sweep","За ними сам вернусь."},
    {Voice::Utug,"m70_help","Я подержу. Говори."},
    {Voice::Tsarev,"m70_first","Кто с дочкой, ко мне."},
    {Voice::Tsarev,"m70_stay","От полосы подальше."}
};
inline constexpr Word Quiet{Voice::None,"","",true};
inline constexpr Word Live{Voice::None,"","Щёлкнула кнопка эфира",true};
inline constexpr Word RecordTone{Voice::None,"","Началась запись на телефон",true};
}
