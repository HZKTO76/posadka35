// №87. На громкой связи Рома и Царёв. Утюг и Рокко у ограды стадиона.
#pragma once
namespace PosadkaRocco
{
inline constexpr double Seconds=3.,ListenSeconds=6.;
enum class Voice {None,Utug,Tsarev,Roma};
enum class Phase {Idle,Entry,Choice,Source,Listen,After,Review};
struct Word {Voice Actor;const char* Id;const char* Text;bool Silent=false;};
inline constexpr Word Quiet{Voice::None,"","",true};
inline constexpr Word Sheet[]={
    {Voice::Roma,"m87_hotel","От отеля доехал нормально?"},
    {Voice::Roma,"m87_tower","Забрал Читырку из-под башни?"},
    {Voice::Roma,"m87_tail","Утюг, за тобой не увязались?"},
    {Voice::Utug,"m87_field","Всё в порядке. Я у стадиона."},
    {Voice::Tsarev,"m87_rotor","Я у вертушки. Видишь пса?"},
    {Voice::Utug,"m87_fence","У ограды. От салюта трясёт."},

    {Voice::Tsarev,"m87_kitchen","Помнишь нашу демку с кухни?"},
    {Voice::Utug,"m87_find","Где ты Рокко звал? Нашёл."},
    {Voice::Tsarev,"m87_demo","Рокко, ко мне. Вот так. Рядом."},
    {Voice::Utug,"m87_collar","Рокко, я только пристегну."},
    {Voice::Tsarev,"m87_wait","Погоди, сейчас ещё бахнет."},
    {Voice::Utug,"m87_gently","Тихо. Я тебя не потащу."},
    {Voice::Tsarev,"m87_roof","Как там на крыше говорили?"},
    {Voice::Utug,"m87_pair","Два коротких свистка. Помню."},
    {Voice::Utug,"m87_door","Рокко, глянь. Дверь открыта."},

    {Voice::Utug,"m87_ear","Гляди, ухо навострил."},
    {Voice::Tsarev,"m87_knows","Голос мой помнит, что ли?"},
    {Voice::Utug,"m87_hand","Ага. Носом в ладонь уткнулся."},
    {Voice::Tsarev,"m87_stay","Посиди с ним. Я подожду."},
    {Voice::Utug,"m87_clip","Есть. Защёлкнул карабин."},
    {Voice::Tsarev,"m87_gate","К воротам, там потише."},
    {Voice::Utug,"m87_slow","Не тяни, брат. Я за тобой."},
    {Voice::Tsarev,"m87_here","Вижу вас. Давайте сюда."},
    {Voice::Utug,"m87_seat","Рокко, давай к двери!"},
    {Voice::Tsarev,"m87_second","И правда, на второй свисток."},
    {Voice::Utug,"m87_shut","Рокко, дай хоть дверь закрою."},
    {Voice::Tsarev,"m87_both","Молодец, Утюг. Жду обоих."},
    {Voice::Utug,"m87_start","Опять бахнуло. Он побежал!"},
    {Voice::Tsarev,"m87_where","Утюг, ты его видишь?"},
    {Voice::Utug,"m87_follow","Да, к выходу. Я за ним."},
    {Voice::Tsarev,"m87_catch","Я у вертушки. Жду вас тут."}
};
inline constexpr Word Cue(Phase P,int Slot,int Signal,int Pick,bool Matched)
{
    if (Slot<0) return Quiet;
    if (P==Phase::Entry && Slot<4)
    {
        const int Keys=Signal&3;
        return Sheet[Slot ? Slot+2:Keys ? Keys-1:1];
    }
    if (Pick<1 || Pick>3 || (Pick==3 && !(Signal&4))) return Quiet;
    if (P==Phase::Source && Slot<3) return Sheet[6+3*(Pick-1)+Slot];
    if (P==Phase::After && Slot<4) return Sheet[15+4*(Matched ? Pick-1:3)+Slot];
    return Quiet;
}
}
