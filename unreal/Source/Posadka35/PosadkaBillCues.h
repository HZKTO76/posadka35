#pragma once
#include "PosadkaBill.h"
#include "PosadkaBillSound.h"

namespace PosadkaBill
{
inline std::optional<Foley::Event> Cue(const Take& From,const Take& To)
{
    using Foley::Event;
    if (From.Now==To.Now) return {};
    switch (To.Now)
    {
    case Phase::Entry:return Event::Entry;
    case Phase::Shots:return Event::Shots;
    case Phase::Brake:return Event::Brake;
    case Phase::Jam:return Event::Bump;
    case Phase::Gate:return To.Choice==2 ? Event::Gate:Event::Door;
    case Phase::Bag:return Event::Bag;
    case Phase::Echo:return Event::Return;
    default:return {};
    }
}
}
