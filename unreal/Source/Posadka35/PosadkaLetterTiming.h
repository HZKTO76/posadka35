#pragma once
namespace PosadkaMothersYard::Foley
{
enum class Event {Arrival, Lift, Pin, Miss, Open, Ask, Truth, Shift, Read, Key, Leave};
inline constexpr int CueMs(Event E){return E==Event::Lift ? 1500:E==Event::Pin ? 2100:-1;}
}
