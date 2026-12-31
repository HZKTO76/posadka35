// №64. Реплики в кинобудке и звук с диска. У мэра остаётся пауза под смех.
#pragma once
namespace PosadkaCinema
{
inline constexpr double Seconds=2.4;
enum class Voice {None,Tsarev,Utug,Victoria,Mayor};
struct Word {Voice Actor;const char* Id;const char* Text;bool Silent=false;};
inline constexpr Word Sheet[]={
    {Voice::Tsarev,"m64_tickets","У Лёхи два билета. На один вечер."},
    {Voice::Utug,"m64_wire","Ты мне за провод ещё должен."},
    {Voice::Tsarev,"m64_fund","Куплет твой. Сто тысяч в гараж."},
    {Voice::Utug,"m64_hum","Всё. Твой припев у меня в голове."},
    {Voice::Tsarev,"m64_console","Слышал, как тебя звали? Садись."},
    {Voice::Victoria,"m64_disc","Диск из отеля. Запись с двух дорожек."},
    {Voice::Tsarev,"m64_mix","Мой мешап поверх. Кто его туда свёл?"},
    {Voice::Mayor,"m64_pier","За пристань. Пересчитай."},
    {Voice::Utug,"m64_envelope","Мэр берёт конверт. А смеётся кто?"},
    {Voice::Utug,"m64_match","Смех сразу после блика на кольце."},
    {Voice::Tsarev,"m64_behind","Кто камеру держит. Слышишь вдох?"},
    {Voice::Utug,"m64_mirror","Клюв и волна. Как на чеке Каспера."},
    {Voice::Utug,"m64_mirror_late","На смехе рука в зеркале дрогнула."},
    {Voice::Tsarev,"m64_bronze","На бронзовой птице то же клеймо."},
    {Voice::Utug,"m64_loud","Царь, там один бас. Ещё раз."},
    {Voice::Tsarev,"m64_glare","Блик ушёл. Давай вернём на кадр."},
    {Voice::Tsarev,"m64_cut","Оставлю один смех. Без гостиницы."},
    {Voice::Victoria,"m64_protect","Тогда меня в кадре не будет."},
    {Voice::Utug,"m64_doubt","А вдруг Рома скажет, что мы склеили?"},
    {Voice::Tsarev,"m64_whole","Пускай Рома увидит весь дубль."},
    {Voice::Victoria,"m64_risk","Я там в стекле. Останови на входе."},
    {Voice::Utug,"m64_cover","Я рядом буду. Прослежу за диском."},
    {Voice::Utug,"m64_time","Кольцо и голос. Время совпало."},
    {Voice::Tsarev,"m64_pair","Лица закрою. Оставлю счётчик."},
    {Voice::Victoria,"m64_compare","У Ромы сверите с оригиналом."},
};
}
