#pragma once
#include "PosadkaSteps.h"
#include "PosadkaStepsSound.h"
#include <optional>
namespace PosadkaSteps
{
inline std::optional<Foley::Event> Cue(const Take& V)
{
    using Foley::Event;
    switch (V.Now)
    {
    case Phase::Start:return Event::Start;
    case Phase::Stride:
        if (V.Braced) return V.Left() ? Event::HelpLeft:Event::HelpRight;
        return V.Left() ? Event::Left:Event::Right;
    case Phase::Slip:return Event::Slip;
    case Phase::Support:return Event::Help;
    case Phase::Rail:return Event::Rail;
    case Phase::Verse:return Event::Record;
    case Phase::Play:return V.Mix==1 ? Event::Voice:V.Mix==2 ? Event::Clean:Event::Duet;
    default:return {};
    }
}
}
