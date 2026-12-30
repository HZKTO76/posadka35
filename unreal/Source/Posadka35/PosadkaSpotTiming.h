// №36. Хлопки на стоянке у ДК. Отсчёт в мс от запуска Run.
#pragma once

namespace PosadkaSpot::Foley
{
enum class Event { Arrival, Run, Miss, Guest, Owner };

inline constexpr int CueMs(int Index)
{
    return Index>=0 && Index<3 ? 1000+Index*1500:-1;
}
}
