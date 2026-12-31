// №72. В ангаре Утюг с Антоном. Царёв и Бпанчик остаются на связи.
#pragma once
namespace PosadkaCargo
{
inline constexpr double Seconds=2.4;
enum class Voice {None,Tsarev,Utug,Anton,Bpanchik};
struct Word {Voice Actor;const char* Id;const char* Text;bool Silent=false;};
inline constexpr Word Sheet[]={
    {Voice::Tsarev,"m72_alone","Решай сам. Я на связи."},
    {Voice::Tsarev,"m72_tape","Дубль оставь. Слышишь?"},
    {Voice::Utug,"m72_sure","Слышу. Мне пора."},
    {Voice::Utug,"m72_saved","Файл уже у Бпанчика."},
    {Voice::Anton,"m72_send","Деньги я уже поменял."},
    {Voice::Utug,"m72_strap","Трос БПАН тоже наш?"},
    {Voice::Utug,"m72_give","Механику. Пусть берёт."},
    {Voice::Utug,"m72_pier","Оставь трос у причала."},
    {Voice::Anton,"m72_clasp","Оба замка. По одному."},
    {Voice::Anton,"m72_caught","Таз заметил подмену!"},
    {Voice::Tsarev,"m72_motor","К полосе идут люди!"},
    {Voice::Tsarev,"m72_crew","Там осталась бригада!"},
    {Voice::Bpanchik,"m72_ask","Кто там под крылом?"},
    {Voice::Utug,"m72_shout","Бпанчик! Механика!"},
    {Voice::Utug,"m72_late","Бпанчик! Да где же…"},
    {Voice::Bpanchik,"m72_out","Вывел! Трос у него."},
    {Voice::Bpanchik,"m72_clear","Вывел! Он под навесом."},
    {Voice::Bpanchik,"m72_lost","Я не понял! Повтори!"},
    {Voice::Anton,"m72_away","Утюг! От окна!"},
    {Voice::Utug,"m72_hurt","Царёв, у нас стреляют!"},
    {Voice::Tsarev,"m72_turn","Я иду к вам, брат."},
    {Voice::Tsarev,"m72_family","Я к людям. Не молчи."},
    {Voice::Anton,"m72_help","Поменял. Наши в курсе."},
    {Voice::Utug,"m72_number","Бпанчик, под крылом!"},
    {Voice::Utug,"m72_band","Бпанчик! Там механик!"},
};
inline constexpr Word Quiet{Voice::None,"","",true};
inline constexpr Word Lid{Voice::None,"","Крышка захлопнулась",true};
inline constexpr Word ShotNoise{Voice::None,"","Выстрел со стороны перрона",true};
}
