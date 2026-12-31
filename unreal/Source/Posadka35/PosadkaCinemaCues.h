// №64. Реплики в кинобудке и звук с диска. У мэра остаётся пауза под смех.
#pragma once
namespace PosadkaCinema
{
inline constexpr double Seconds=2.4;
enum class Voice {None,Tsarev,Utug,Victoria,Mayor};
struct Word {Voice Actor;const char* Id;const char* Text;bool Silent=false;};
inline constexpr Word Sheet[]={
    {Voice::Tsarev,"m64_tickets","У Лёхи два билета."},
    {Voice::Utug,"m64_wire","За провод с тебя."},
    {Voice::Tsarev,"m64_fund","Сто тысяч в гараж, брат!"},
    {Voice::Utug,"m64_hum","Твой припев аж прилип."},
    {Voice::Tsarev,"m64_console","Тебя звали. Садись."},
    {Voice::Victoria,"m64_disc","Диск из отеля. Два трека."},
    {Voice::Tsarev,"m64_mix","Кто сюда свёл мой мешап?"},
    {Voice::Mayor,"m64_pier","За пристань."},
    {Voice::Utug,"m64_envelope","Мэру конверт. Чей смех?"},
    {Voice::Utug,"m64_match","Блик на кольце. И смех."},
    {Voice::Tsarev,"m64_behind","Слышишь вдох за камерой?"},
    {Voice::Utug,"m64_mirror","Клюв и волна. Как на чеке"},
    {Voice::Utug,"m64_mirror_late","Смешок. Рука дрогнула."},
    {Voice::Tsarev,"m64_bronze","На птице то же клеймо."},
    {Voice::Utug,"m64_loud","Царь, там бас. Ещё раз."},
    {Voice::Tsarev,"m64_glare","Блик ушёл. Кадр назад."},
    {Voice::Tsarev,"m64_cut","Вырежу смех. Отель уберу."},
    {Voice::Victoria,"m64_protect","Меня там не будет?"},
    {Voice::Utug,"m64_doubt","Рома ж скажет, склеили."},
    {Voice::Tsarev,"m64_whole","Роме покажем всё."},
    {Voice::Victoria,"m64_risk","Я в стекле! Стой. Вон я."},
    {Voice::Utug,"m64_cover","Глаз с диска не спущу."},
    {Voice::Utug,"m64_time","Кольцо и смех совпали."},
    {Voice::Tsarev,"m64_pair","Скрою лица. Время видно."},
    {Voice::Victoria,"m64_compare","У Ромы сверите с диском."},
};
}
