// №71 «Слишком громко». Утюг и Царёв у стойки, Антон и Бпанчик на связи.
#pragma once
namespace PosadkaRelay
{
inline constexpr double Seconds=2.4;
enum class Voice {None,Tsarev,Utug,Anton,Bpanchik};
struct Word {Voice Actor;const char* Id;const char* Text;bool Silent=false;};
inline constexpr Word Sheet[]={
    {Voice::Tsarev,"m71_quiet","Пусто у сетки."},
    {Voice::Tsarev,"m71_full","Не все разошлись."},
    {Voice::Utug,"m71_hall","В зале. Ты ж сам звал."},
    {Voice::Utug,"m71_dad","Отец с дочкой у сетки."},
    {Voice::Tsarev,"m71_warned","Антон уже в ангаре?"},
    {Voice::Tsarev,"m71_truth","Ты чего от меня таишь?"},
    {Voice::Utug,"m71_knock","Лови мои два стука."},
    {Voice::Utug,"m71_again","Потерял меня? Ещё раз."},
    {Voice::Utug,"m71_here","Антон, приём. Я тут."},
    {Voice::Anton,"m71_case","Чемодан у тебя?"},
    {Voice::Utug,"m71_paper","Номер один на всех?"},
    {Voice::Anton,"m71_fake","Тазу сойдут фальшивки."},
    {Voice::Anton,"m71_fly","Утюг, летишь со мной."},
    {Voice::Tsarev,"m71_stop","Антон! Он тут при чём?"},
    {Voice::Anton,"m71_choice","Ты ему кто? Командир?"},
    {Voice::Tsarev,"m71_friend","Друг. Я ему друг."},
    {Voice::Anton,"m71_ask","У него спроси. Отбой."},
    {Voice::Utug,"m71_return","Я сам решу, брат."},
    {Voice::Utug,"m71_pilot","А если я откажусь?"},
    {Voice::Anton,"m71_alone","Сам полечу. Решай."},
    {Voice::Bpanchik,"m71_rust","На первой — ржа до дыр."},
    {Voice::Bpanchik,"m71_verse","А за стеклом весь мир."},
    {Voice::Utug,"m71_keep","Бпанчик, я записал."},
    {Voice::Utug,"m71_seat","Два места. Вижу талон."},
    {Voice::Utug,"m71_promise","Бпанчик держит слово."},
    {Voice::Utug,"m71_assist","Так. Антон, мы здесь."},
    {Voice::Utug,"m71_pin","Отец прислал мне точку."},
    {Voice::Utug,"m71_radio","Слышишь? Зовут с поля."},
};
inline constexpr Word Quiet{Voice::None,"","",true};
inline constexpr Word Call{Voice::None,"","Щёлкнула клавиша передачи",true};
inline constexpr Word Tape{Voice::None,"","Утюг включил запись",true};
}
