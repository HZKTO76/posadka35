// №34. Начало сигнала отсчитывается от запуска фрагмента в миллисекундах.
#pragma once
namespace PosadkaHome::Foley
{
enum class Event { Arrival, Keys, Demo, Neighbor, Tape, Miss, Start, Sofa };

inline constexpr int CueMs(Event Cue)
{
    switch (Cue)
    {
    case Event::Demo:return 1500;
    case Event::Neighbor:return 1250;
    case Event::Tape:return 1750;
    case Event::Start:return 1300;
    default:return 0;
    }
}
}
