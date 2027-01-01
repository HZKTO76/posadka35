// №83 «Чужая бронза». У каждого голоса свой ключ, одна позиция длится три секунды.
#pragma once
namespace PosadkaWharf
{
inline constexpr double Seconds=3.,ListenSeconds=5.4;
enum class Voice {None,Utug,Tsarev,Batya,Gosha};
enum class Phase {Idle,Entry,Choice,Source,Listen,After,Review};
struct Word {Voice Actor;const char* Id;const char* Text;bool Silent=false;};
inline constexpr Word Quiet{Voice::None,"","",true};
inline constexpr Word Sheet[]={
    {Voice::Utug,"m83_loop","Нас у кафе ждал старый дубль."},
    {Voice::Utug,"m83_roma","Рома узнал голос. Он здесь."},
    {Voice::Utug,"m83_alone","Царь, мы тут с тобой одни."},
    {Voice::Utug,"m83_vika","Викин ключ на обеих дорожках."},
    {Voice::Tsarev,"m83_ring","Бать, а чей был перстень?"},
    {Voice::Batya,"m83_air","Да в эфире про него болтали."},
    {Voice::Tsarev,"m83_mute","Я этот кусок вырезал."},
    {Voice::Tsarev,"m83_show","Чья бронза? Дай угадаю."},
    {Voice::Batya,"m83_prize","С кубка осталась. С наших гонок."},
    {Voice::Utug,"m83_wheels","Мы за диски гоняли, Бать."},
    {Voice::Tsarev,"m83_name","Гош, выходи. Слышу тебя."},
    {Voice::Batya,"m83_wait","Ты чего орёшь? Я один пришёл."},
    {Voice::Utug,"m83_second","А кто там скрипит за дверью?"},
    {Voice::Tsarev,"m83_mark","У нас оттиск с весов остался."},
    {Voice::Utug,"m83_number","Тот же номер, что на бронзе."},
    {Voice::Batya,"m83_turn","Царь, отверни её от окна."},
    {Voice::Utug,"m83_hold","Гош, а как тебе наш концерт?"},
    {Voice::Utug,"m83_cover","Ты же нам зал снимал, Гош?"},
    {Voice::Tsarev,"m83_own","Мы у тебя играли. Помнишь?"},
    {Voice::Gosha,"m83_date","На Санины девять дней."},
    {Voice::Tsarev,"m83_stage","Я твой перстень со сцены видел."},
    {Voice::Gosha,"m83_gift","Фигурку мне отец подарил."},
    {Voice::Batya,"m83_took","Я у Гоши её украл. И диск."},
    {Voice::Tsarev,"m83_bag","А нас с другом послал за сумкой."}
};

// Road — оставили ли Рому на линии в №82. Sample — удалось заметить склейку.
// Tape — сохранился ли оттиск из антикварной лавки.
inline constexpr Word Cue(Phase P,int Slot,bool Tape,bool Sample,int Pick,bool Matched,int Road,bool Passed)
{
    if (Slot<0) return Quiet;
    if (P==Phase::Entry && Slot<4)
        return Sheet[Slot ? 3+Slot:Sample ? 0:Road>=1 && Road<=3 ? Road:2];
    if (Pick<1 || Pick>3 || (Pick==3 && !Tape)) return Quiet;
    if (P==Phase::Source && Slot<3) return Sheet[7+3*(Pick-1)+Slot];
    if (P==Phase::After && Slot<6)
        return Sheet[Slot ? 18+Slot:Matched ? 16:Passed ? 17:18];
    return Quiet;
}
}
