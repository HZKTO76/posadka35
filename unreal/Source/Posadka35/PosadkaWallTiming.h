// №43. Такты спада у двух микрофонов и после сведения.
#pragma once
namespace PosadkaWall::Foley
{
enum class Event {Arrival,Wall,Pipe,Difference,Miss,Voices,Full,Edit,Walk};
inline constexpr int CueMs(Event E)
{
    return E==Event::Wall || E==Event::Pipe ? 2100:E==Event::Difference ? 3100:-1;
}
}
