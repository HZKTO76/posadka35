// №61. Реплики и события камеры. Время одного речевого окна в мс.
#pragma once

namespace PosadkaCylinder
{
enum class Event {None,Intro,Song,Own,Rent,Kept,Missed,Done,Whole,Clip,Vintage,Bad};
enum class Voice {None,Tsarev,Utug};
inline constexpr int DurationMs=2800;

struct Word
{
    const char* Key;
    Voice Role;
    const char* Text;
};

inline constexpr Word Part(Event E)
{
    using enum Voice;
    switch (E)
    {
    case Event::Intro:return {"m61_eight",Utug,"Четыре да четыре. Восемь на двоих."};
    case Event::Song:return {"m61_knock",Tsarev,"Два удара. Запишем, как обещал."};
    case Event::Own:return {"m61_own",Utug,"Царь, на своей. Проведи её ровно."};
    case Event::Rent:return {"m61_rent",Utug,"За Тройку сто тысяч. За день, Царь!"};
    case Event::Done:return {"m61_again",Utug,"Есть круг. Я ещё дубль сниму, хочешь?"};
    case Event::Whole:return {"m61_glass",Utug,"Есть все три. Даже отражение поймал."};
    case Event::Clip:return {"m61_yard",Tsarev,"Снимаем нашу. Бпанчик, зови двор!"};
    case Event::Vintage:return {"m61_vintage",Tsarev,"Давай Тройку. Сто тысяч из наших."};
    case Event::Bad:return {"m61_back",Utug,"Стоп, Царь. Давай вернёмся в карман."};
    default:return {"",None,""};
    }
}
inline constexpr const char* Say(Event E){return Part(E).Text;}
inline constexpr const char* Who(Event E)
{
    switch (Part(E).Role)
    {
    case Voice::Tsarev:return "ЦАРЁВ";
    case Voice::Utug:return "УТЮГ";
    default:return "";
    }
}
}
