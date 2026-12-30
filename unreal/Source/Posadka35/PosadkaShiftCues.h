// События привязаны к переходу, а не к длительности кадра.
#pragma once
#include "PosadkaShift.h"
#include "PosadkaShiftSound.h"
#include <optional>

namespace PosadkaShift
{
inline std::optional<Foley::Event> Cue(const Take& From,const Take& To)
{
    using Foley::Event;
    if (From.Selected!=To.Selected) return Event::Paper;
    if (From.Now==To.Now) return {};
    switch (To.Now)
    {
    case Phase::Greeting: return Event::Service;
    case Phase::Inspect: return To.Selected==To.Target ? Event::Stamp:Event::Paper;
    case Phase::Slide: return Event::Slide;
    case Phase::Catch: return Event::Catch;
    case Phase::Spill: return Event::Spill;
    case Phase::Reply: return To.Choice==2 ? Event::Scuffle:To.Choice==3 ? Event::Call:Event::Paper;
    case Phase::Address: return To.Choice==2 ? Event::Latch:Event::Tear;
    default:return {};
    }
}
}
