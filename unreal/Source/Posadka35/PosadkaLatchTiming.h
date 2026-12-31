// №44 «Чужие ключи». Миллисекунды от начала текущего звука.
#pragma once
namespace PosadkaLatch::Foley
{
enum class Event {Arrival,Knock,Miss,Neighbours,Fight,Proof,Tray,Exit};
inline constexpr int CueMs(Event E)
{
    return E==Event::Knock ? 150:E==Event::Tray ? 1800:-1;
}
}
