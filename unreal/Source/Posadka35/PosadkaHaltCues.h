// №79. Антон не произносит ни слова. На паузе друзья остаются с ним.
#pragma once
namespace PosadkaHalt
{
inline constexpr double Seconds=3.,LiftSeconds=3.6,ListenSeconds=3.6;
enum class Voice {None,Utug,Tsarev};
enum class Phase {Idle,Entry,Lift,Choice,Source,Listen,After,Review};
struct Word {Voice Actor;const char* Id;const char* Text;bool Silent=false;};
inline constexpr Word Quiet{Voice::None,"","",true};
inline constexpr Word Sheet[]={
    {Voice::Tsarev,"m79_soon","Врач уже в пути. Антон, слышишь?"},
    {Voice::Tsarev,"m79_hut","Седьмая. Утюг, вон его куртка."},
    {Voice::Utug,"m79_ice","Антоха, это мы. Руки ледяные."},
    {Voice::Tsarev,"m79_breath","Бери под плечо. На выдохе."},
    {Voice::Utug,"m79_hold","Держу. Вот так. Я здесь."},
    {Voice::Utug,"m79_catch","Стой, соскользнул! Всё, поймал."},
    {Voice::Tsarev,"m79_door","Я за врачом. Не отпускай его."},
    {Voice::Utug,"m79_word","Витя так и не выбил ни слова."},
    {Voice::Tsarev,"m79_rhyme","Он наш куплет просил. Помнишь?"},
    {Voice::Utug,"m79_verse","Весь двор на пузе, свет в окне…"},
    {Voice::Tsarev,"m79_pain","Врач сказал, боль уже прошла."},
    {Voice::Utug,"m79_hand","Сожми мне руку, если слышишь."},
    {Voice::Tsarev,"m79_return","Врач вернул мне вот это."},
    {Voice::Tsarev,"m79_stay","…и два билета в куртке у меня."},
    {Voice::Utug,"m79_twice","Два раза, Царь. Прямо в ладонь."},
    {Voice::Tsarev,"m79_ticket","Билет на наш клип. Место два."},
    {Voice::Utug,"m79_near","Первое он всегда оставлял тебе."},
    {Voice::Tsarev,"m79_empty","Не садись на второе. Даже там."}
};
inline constexpr Word Cue(Phase P,int I,bool Called,bool Caught,int Pick)
{
    if (I<0) return Quiet;
    if (P==Phase::Entry && I<3) return Sheet[I ? 1+I:Called ? 0:1];
    if (Pick<1 || Pick>3) return Quiet;
    if (P==Phase::Source && I<3) return Sheet[I ? 5+2*(Pick-1)+I:Caught ? 4:5];
    if (P==Phase::After && I<4) return Sheet[I ? 14+I:11+Pick];
    return Quiet;
}
}
