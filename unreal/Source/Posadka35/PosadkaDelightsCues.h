#pragma once
#include "PosadkaDelights.h"
#include "PosadkaDelightsSound.h"
#include <optional>
namespace PosadkaDelights
{
inline std::optional<Foley::Event> Cue(const Take& V)
{
    using Foley::Event;
    switch (V.Now)
    {
    case Phase::Doors:return Event::Doors;
    case Phase::Case:return Event::Case;
    case Phase::Show:return V.Mix==1 ? Event::Count:V.Mix==2 ? Event::Clean:Event::Duet;
    case Phase::Answer:return V.Marked() ? Event::Bell:Event::Miss;
    case Phase::Slide:return Event::Take;
    case Phase::Pay:return V.Choice==1 ? Event::Give:V.Choice==2 ? Event::Keep:Event::Solo;
    default:return {};
    }
}
}
