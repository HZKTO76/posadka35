// №75 «Дыши, брат». Ответ на последнюю реплику из кабины в №74.
#pragma once

namespace PosadkaPier
{
inline constexpr double Seconds=2.6;
enum class Voice {None,Utug,Anton,Tsarev};
struct Word {Voice Actor;const char* Id;const char* Text;bool Silent=false;};
inline constexpr Word Quiet{Voice::None,"","",true};
inline constexpr Word Lift{Voice::None,"","Вода хлещет о борт. Скрип уключины",true};

inline constexpr Word Sheet[]={
    {Voice::Tsarev,"m75_together","Скажем. Вместе. Дыши, брат."},
    {Voice::Tsarev,"m75_breathe","Я здесь. Дыши со мной."},
    {Voice::Utug,"m75_arm","Правую не чувствую."},
    {Voice::Utug,"m75_swim","Плыву. Антон за крылом."},
    {Voice::Anton,"m75_wing","Живой я! Лодку сюда!"},
    {Voice::Utug,"m75_grip","Левой держу."},
    {Voice::Tsarev,"m75_gunwale","Беру за борт. Раз. Два!"},
    {Voice::Tsarev,"m75_deck","Наш трос под досками!"},
    {Voice::Tsarev,"m75_tow","Дай трос! Тянем вместе."},
    {Voice::Anton,"m75_clear","Я сам. Утюга бери!"},
    {Voice::Utug,"m75_phone","Это телефон Бпанчика?"},
    {Voice::Tsarev,"m75_found","Да. Механик вернул."},
    {Voice::Utug,"m75_memory","Помнишь его первый дубль?"},
    {Voice::Tsarev,"m75_keys","Он ключами отбивал такт."},
    {Voice::Utug,"m75_father","К его отцу пойдём вдвоём."},
    {Voice::Utug,"m75_minute","Давай минуту помолчим."}
};

inline constexpr Word Cue(int PhaseNumber,int I,bool Hurt,bool Mechanic,bool LastCall,int Pick,bool UnderDeck)
{
    if (I<0 || I>2) return Quiet;
    switch (PhaseNumber)
    {
    case 1:return Sheet[I==0 ? (LastCall ? 0:1):I==1 ? (Hurt ? 2:3):4];
    case 3:return !I && Hurt ? Sheet[5]:Quiet;
    case 5:return I==1 ? Lift:Sheet[I==2 ? 9:Pick==2 ? (UnderDeck ? 7:8):6];
    case 6:return Sheet[I==2 ? (LastCall ? 14:15):(Mechanic ? 10:12)+I];
    default:return Quiet;
    }
}
}
