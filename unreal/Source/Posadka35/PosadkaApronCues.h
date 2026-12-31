// №73. Перрон. В наушниках у Царёва сначала мастер, затем общий канал.
#pragma once
namespace PosadkaApron
{
inline constexpr double Seconds=2.4;
enum class Voice {None,Tsarev,Utug,Bpanchik};
struct Word {Voice Actor;const char* Id;const char* Text;bool Silent=false;};
inline constexpr Word Sheet[]={
    {Voice::Bpanchik,"m73_wings","Царь! Смотри под крыло!"},
    {Voice::Tsarev,"m73_saved","Вижу. Механик вышел."},
    {Voice::Tsarev,"m73_lost","Механика не вижу!"},
    {Voice::Bpanchik,"m73_off","Музыку выключи!"},
    {Voice::Bpanchik,"m73_father","Бате скажи… Я не гнал."},
    {Voice::Bpanchik,"m73_broken","Бате ска… Приём!"},
    {Voice::Utug,"m73_left","Влево! Механик машет!"},
    {Voice::Utug,"m73_right","Справа калитка цела!"},
    {Voice::Bpanchik,"m73_team","Наши вышли. Ещё двое…"},
    {Voice::Bpanchik,"m73_crowd","Дочку поднял. Вижу их."},
    {Voice::Tsarev,"m73_check","Бпанчик? Приём."},
    {Voice::Utug,"m73_gone","Царь… Погибли. Все трое."},
    {Voice::Tsarev,"m73_crew","Бригаду за сетку. Бегом!"},
    {Voice::Tsarev,"m73_dad","Слышь, отец! Бери её!"},
    {Voice::Tsarev,"m73_air","БПАН, колонну к воротам!"},
    {Voice::Tsarev,"m73_chat","Кинул точку. Забирайте."},
    {Voice::Utug,"m73_clear","Люди внизу. Мы на борт."},
    {Voice::Utug,"m73_back","Я за ними. Жди меня."},
    {Voice::Utug,"m73_early","Их забрали. Я к Антону."},
    {Voice::Tsarev,"m73_record","Я сам скажу его бате."},
    {Voice::Tsarev,"m73_empty","Что он про отца сказал?"},
    {Voice::Tsarev,"m73_backhere","Утюг. Я с тобой. Дыши."},
    {Voice::Tsarev,"m73_tape","Его дубль сохрани."},
    {Voice::Bpanchik,"m73_warned","Царь! Ты был прав."},
};
inline constexpr Word Quiet{Voice::None,"","",true};
inline constexpr Word StopMusic{Voice::None,"","Сухой щелчок. Музыка обрывается",true};
inline constexpr Word Gunfire{Voice::None,"","Три выстрела. Рация умолкает",true};
inline constexpr Word WindCue{Voice::None,"","Ветер бьёт по сетке",true};
}
