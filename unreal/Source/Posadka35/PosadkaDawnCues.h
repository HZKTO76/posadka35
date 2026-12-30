#pragma once
#include "PosadkaDawn.h"
#include "PosadkaDawnSound.h"
namespace PosadkaDawn
{
inline std::optional<Foley::Event> Cue(const Take& V)
{
    using Foley::Event;
    switch (V.Now)
    {
    case Phase::Knock:return Event::Knock;
    case Phase::ParcelShot:return V.Route==1 ? Event::Paper:V.Route==2 ? Event::Fare:
        V.Route==3 ? Event::Foundry:Event::Speaker;
    case Phase::Bird:return Event::Bird;
    case Phase::Count:return Event::Record;
    case Phase::Answer:if (V.Duet()) return Event::Answer;break;
    default:break;
    }
    return {};
}
}
