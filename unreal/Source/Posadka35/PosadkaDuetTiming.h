#pragma once

namespace PosadkaDuet::Foley
{
enum class Event { Arrival, Foyer, Stage, Start, Miss, Deal, Remix, Read, Refund, Receipts, Call, Close };

inline constexpr int CueMs(int Index)
{
    return Index >= 0 && Index < 3 ? 1000 + 1300 * Index : -1;
}
}
