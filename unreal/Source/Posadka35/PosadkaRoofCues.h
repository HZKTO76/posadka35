// №86. Спор над машинным отделением и звонок Роме из-за парапета.
#pragma once
namespace PosadkaRoof
{
inline constexpr double Seconds=3.,ListenSeconds=5.4;
enum class Voice {None,Utug,Tsarev,Gosha,LugMug,Roma};
enum class Phase {Idle,Entry,Listen,After,Choice,Source,Review};
struct Word {Voice Actor;const char* Id;const char* Text;bool Silent=false;};
inline constexpr Word Quiet{Voice::None,"","",true};
inline constexpr Word Sheet[]={
    {Voice::Tsarev,"m86_lead","Утюг, за мной. Тут выход."},
    {Voice::Tsarev,"m86_lead_tape","Тише. Он про тебя говорил."},
    {Voice::Utug,"m86_way","Царь, стой. Слышишь голоса?"},
    {Voice::Utug,"m86_way_tape","Меня тут оставить? Ну уж нет."},
    {Voice::Gosha,"m86_guest","Луг Муг? Ты ж в Харовск-Сити."},
    {Voice::LugMug,"m86_dawn","К утру вернёшь товар. Весь."},
    {Voice::Gosha,"m86_promise","Двое за него уже взялись."},
    {Voice::Utug,"m86_hatch","Царь, люк сейчас хлопнет."},
    {Voice::Tsarev,"m86_wind","Прижму на порыве. Глянь ленту."},
    {Voice::LugMug,"m86_dog","Пса им не дадут. Рокко зови."},
    {Voice::Gosha,"m86_call","Как? Сосиской поманить?"},
    {Voice::LugMug,"m86_whistle","Два свистка. Он сам в машину."},
    {Voice::Utug,"m86_remember","Два коротких. Запомнил."},
    {Voice::LugMug,"m86_noise","Слышал? Там кто-то есть."},
    {Voice::Gosha,"m86_loose","Люк. Он тут третью зиму бьёт."},
    {Voice::Tsarev,"m86_still","Тихо. Даже не дыши."},
    {Voice::Utug,"m86_clear","Ушли. Про пса я не расслышал."},
    {Voice::Roma,"m86_hello","Алло. Я внизу. Где вы?"},
    {Voice::Tsarev,"m86_below","Над тобой. Видишь Читырку?"},
    {Voice::Utug,"m86_below_utug","Мы на крыше. Ты у Читырки?"},
    {Voice::Tsarev,"m86_give","Заберёшь ключи у нас. Спрячь её."},
    {Voice::Tsarev,"m86_keep","Ключи у нас. Не трогай её."},
    {Voice::Tsarev,"m86_warn","Ключи твои. Утюга тут пасут."},
    {Voice::Roma,"m86_hide","Понял. Угоню к нам в гараж."},
    {Voice::Roma,"m86_leave","Ладно. Только здесь эвакуатор."},
    {Voice::Roma,"m86_watch","Спрячу её и вернусь за Утюгом."},
    {Voice::Utug,"m86_home","Не сдери ей пузо на въезде."},
    {Voice::Utug,"m86_late","Царь, давай тогда побыстрей."},
    {Voice::Utug,"m86_thanks","Спасибо, Царь. Я слышал."}
};
inline constexpr Word Cue(Phase P,int Slot,int Signal,int Pick,bool Matched)
{
    if (Slot<0) return Quiet;
    if (P==Phase::Entry && Slot<6) return Sheet[Slot ? Slot+3:Signal&3];
    if (P==Phase::After && Slot<4) return Sheet[(Matched ? 9:13)+Slot];
    if (P!=Phase::Source || Pick<1 || Pick>3 || Slot>=5) return Quiet;
    if (Slot==0) return Sheet[17];
    if (Slot==1) return Sheet[(Signal&2) ? 19:18];
    return Sheet[19+3*(Slot-2)+Pick];
}
}
