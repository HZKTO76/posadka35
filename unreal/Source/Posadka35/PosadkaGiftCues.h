// №82. «Гостинец от Бати». Тишина на выборе, прослушивании и разборе.
#pragma once
namespace PosadkaGift
{
inline constexpr double Seconds=3.,ListenSeconds=5.4;
enum class Voice {None,Utug,Tsarev,Batya,Roma};
enum class Phase {Idle,Entry,Choice,Source,Listen,After,Review};
struct Word {Voice Actor;const char* Id;const char* Text;bool Silent=false;};
inline constexpr Word Quiet{Voice::None,"","",true};
inline constexpr Word Sheet[]={
    {Voice::Utug,"m82_ring","Царь, про перстень ты молчал?"},
    {Voice::Utug,"m82_post","За постом он про перстень знал."},
    {Voice::Utug,"m82_yard","Во дворе шумело. Ты говорил?"},
    {Voice::Utug,"m82_box","Из бокса звонить не мог. А ты?"},
    {Voice::Tsarev,"m82_silent","Я про кольцо ни слова, брат."},
    {Voice::Batya,"m82_tea","Чай на окне. Ключи под блюдцем."},
    {Voice::Tsarev,"m82_sugar","У Бати чай всегда без сахара."},
    {Voice::Utug,"m82_ask","Ром, послушай, что за дверью."},
    {Voice::Roma,"m82_hotel","Сравню со смехом из гостиницы."},
    {Voice::Roma,"m82_laugh","Погоди. Там кто-то смеётся."},
    {Voice::Utug,"m82_off","Телефон гасим. Дальше сами."},
    {Voice::Tsarev,"m82_bass","Как на репе. Я слушаю низ."},
    {Voice::Utug,"m82_track","Ром, держи дорожку из «Севера»."},
    {Voice::Roma,"m82_mix","Сведу по ключам. Как ты учил."},
    {Voice::Batya,"m82_wait","Царь, друг твой пусть тут ждёт."},
    {Voice::Utug,"m82_breath","Дважды. И вдох в том же месте."},
    {Voice::Tsarev,"m82_tile","Ключом о кафель. Совсем близко."},
    {Voice::Roma,"m82_take","Тот же смех. У меня есть дубль."},
    {Voice::Roma,"m82_gosha","За дверью Гоша. Голос его."},
    {Voice::Utug,"m82_alone","По одному к нему не пойдём."},
    {Voice::Roma,"m82_vika","Вика роняет ключ. Это запись."},
    {Voice::Batya,"m82_bronze","Бронзу берите. К судоходству."},
    {Voice::Tsarev,"m82_together","В этот раз сведём его вдвоём."},
    {Voice::Tsarev,"m82_promise","Ты со мной. Как договаривались."}
};

inline constexpr Word Cue(Phase P,int Slot,bool Tape,bool Sample,int Pick,bool Matched,int Road)
{
    if (Slot<0 || Slot>=4) return Quiet;
    if (P==Phase::Entry)
    {
        if (Slot) return Sheet[3+Slot];
        return Sheet[Road>=1 && Road<=5 ? (Road+1)/2:0];
    }
    if (Pick<1 || Pick>3 || (Pick==3 && !Tape)) return Quiet;
    if (P==Phase::Source)
    {
        if (Slot>=3) return Quiet;
        if (Slot==2) return Sheet[14];
        if (Pick==1) return Sheet[Slot==0 ? 7:Sample ? 8:9];
        return Sheet[(Pick==2 ? 10:12)+Slot];
    }
    if (P==Phase::After)
    {
        if (Slot==0) return Sheet[Matched ? 15:16];
        if (Slot==1) return Sheet[Pick==1 ? Sample ? 17:18:Pick==2 ? 19:20];
        return Sheet[Slot==2 ? 21:Matched ? 22:23];
    }
    return Quiet;
}
}
