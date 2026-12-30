// №33. Единая привязка команды к звуку в миллисекундах.
#pragma once
namespace PosadkaCheckout::Foley
{
enum class Event { Alarm,Shutter,Impact,Bag,Front,Bus,Laundry,Kitchen,Wheels,Ramp,Clear,Home };

// Момент звукового сигнала для сверки с вводом. Ноль означает отсутствие команды.
inline constexpr int CueMs(Event Cue)
{
    switch (Cue)
    {
    case Event::Shutter:return 1350;
    case Event::Front:return 1250;
    case Event::Bus:return 1550;
    case Event::Laundry:return 1800;
    case Event::Kitchen:return 1400;
    case Event::Wheels:return 1700;
    case Event::Ramp:return 1300;
    default:return 0;
    }
}
}
