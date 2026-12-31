// №58. Один источник для дорожных событий, субтитров и листа записи.
#pragma once

namespace PosadkaEscape
{
enum class Event {None,Start,Keys,Witness,All,Yard,Bypass,Near,Seen,Slow,Switch,Lost,Found,Clear,Arrive};
enum class Voice {None,Tsarev,Utug,Roma};
inline constexpr int DurationMs=2400;
struct Cue
{
    const char* Key;
    Voice Role;
    const char* Text;
};
inline constexpr Cue Say(Event E)
{
    using enum Voice;
    switch (E)
    {
    case Event::Start:return {"m58_drive",Tsarev,"До двора я. Потом ты."};
    case Event::Keys:return {"m58_keys",Utug,"Ты обещал мне руль. Во дворе."};
    case Event::Witness:return {"m58_witness",Utug,"Одни у сторожа остались."};
    case Event::All:return {"m58_all",Utug,"Смотри, все за нами!"};
    case Event::Yard:return {"m58_yard",Utug,"Заезжай во двор."};
    case Event::Bypass:return {"m58_far",Utug,"Через дальний? Поехали."};
    case Event::Near:return {"m58_near",Utug,"Тут встань. Меняемся."};
    case Event::Seen:return {"m58_seen",Tsarev,"Они видят. Рано!"};
    case Event::Slow:return {"m58_slow",Utug,"Рано! Сначала остановись."};
    case Event::Switch:return {"m58_switch",Utug,"Руль у меня. Глянь назад."};
    case Event::Lost:return {"m58_lost",Tsarev,"В зеркалах пусто. Тише."};
    case Event::Found:return {"m58_found",Tsarev,"Опять сели на хвост!"};
    case Event::Clear:return {"m58_clear",Tsarev,"Ушли. Теперь к Роме."};
    case Event::Arrive:return {"m58_bag",Roma,"Моя доля влезла в мешок?"};
    default:return {"",None,""};
    }
}
inline constexpr const char* Who(Event E)
{
    switch (Say(E).Role)
    {
    case Voice::Tsarev:return "ЦАРЁВ";
    case Voice::Utug:return "УТЮГ";
    case Voice::Roma:return "РОМА";
    default:return "";
    }
}
inline constexpr const char* Line(Event E){return Say(E).Text;}
}
