// №90. Фон телефонного звонка связывает площадь и пентхаус.
#pragma once
namespace PosadkaPardon
{
inline constexpr double Seconds=3.;
// №91. В телефонной копии остались предложение, вопрос и ответ Ильи.
inline constexpr int OfferFirst=3;
inline constexpr double OfferStart=OfferFirst*Seconds,OfferLength=3*Seconds;
enum class Phase {Idle,Call,Scan,Clue,Choice,Message,Pass,Trap,Switch,Raid,Review};
enum class Voice {None,Tsarev,Utug,Ilya,Gosha,Officer};
struct Word {Voice Actor;const char* Id;const char* Text;bool Silent=false;};
inline constexpr Word Quiet{Voice::None,"","",true};
inline constexpr Word Sheet[]={
    {Voice::Tsarev,"m90_collar","Рокко... Один ошейник."},
    {Voice::Tsarev,"m90_pier","Всё ждёт шкипера у воды."},
    {Voice::Tsarev,"m90_bank","Пёс и шкипер живы. Двое нет."},
    {Voice::Tsarev,"m90_watch","Спасибо за свет, дежурный."},
    {Voice::Ilya,"m90_lawyer","Илья Черемных. Я адвокат."},
    {Voice::Ilya,"m90_mayor","Мэр снял вас с розыска."},
    {Voice::Ilya,"m90_offer","Диск в обмен на помилование."},
    {Voice::Tsarev,"m90_names","Утюга тоже? Там две фамилии?"},
    {Voice::Ilya,"m90_window","Обе. В окошко на площади."},

    {Voice::Tsarev,"m90_drag","Третий удар опять отстаёт."},
    {Voice::Tsarev,"m90_clock","Так часы у Гоши бьют."},

    {Voice::Tsarev,"m90_tell","Брат, я на площади. С диском."},
    {Voice::Tsarev,"m90_bells","У адвоката слышно ваши часы."},
    {Voice::Tsarev,"m90_paper","Черемных обещал за нас обоих."},
    {Voice::Utug,"m90_send","Скинь звонок. Я сохраню."},
    {Voice::Utug,"m90_wait","Не отдавай без меня. Слышишь?"},
    {Voice::Utug,"m90_voicemail","Царь, ты где? Я свёл припев."},
    {Voice::Utug,"m90_mash","Старый бит и твой куплет."},
    {Voice::Utug,"m90_home","Вернёшься, вместе дослушаем."},

    {Voice::Gosha,"m90_disc","Диск у меня. Можешь идти."},
    {Voice::Tsarev,"m90_deal","Гоша? А где наши бумаги?"},
    {Voice::Officer,"m90_square","Руки вверх! От окна отошёл!"},
    {Voice::Tsarev,"m90_friend","Утюг тут ни при чём!"},
    {Voice::Utug,"m90_copy","Запись у меня. Не пропадёт."},
    {Voice::Utug,"m90_line","Царь? Почему ты молчишь?"},
    {Voice::Utug,"m90_unread","Так и не перезвонил..."},
    {Voice::Officer,"m90_door","Полиция! Откройте дверь!"},
    {Voice::Utug,"m90_roma","Ром, они здесь. Зови Дюшу!"},
    {Voice::Utug,"m90_gear","Сейчас. Я в наушниках был."},
    {Voice::Officer,"m90_room","Руки на виду! Медленно!"}
};

inline constexpr Word Cue(Phase P,int I,int Rescue,bool Roma,bool Heard,int Pick)
{
    if (I<0 || Rescue<1 || Rescue>4) return Quiet;
    if (P==Phase::Call && I<6) return Sheet[!I ? Rescue-1:3+I];
    if (P==Phase::Clue && Heard && I<2) return Sheet[9+I];
    if (Pick!=1 && Pick!=2) return Quiet;
    if (P==Phase::Message && I<3)
        return Sheet[Pick==2 ? 16+I:I==0 ? 11:I==1 ? (Heard ? 12:13):(Heard ? 14:15)];
    if (P==Phase::Trap && I<4) return Sheet[19+I];
    if (P==Phase::Raid && I<4) return Sheet[I==0 ? (Pick==2 ? 25:Heard ? 23:24):I==1 ? 26:I==2 ? (Roma ? 27:28):29];
    return Quiet;
}
}
