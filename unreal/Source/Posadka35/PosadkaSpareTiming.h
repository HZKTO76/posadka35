// №45 «Сдача мелочью». Время от начала фазы в миллисекундах.
#pragma once
namespace PosadkaSpare::Foley
{
enum class Event {Arrival,Ring,Spare,Coin,Return,Roll,Miss,Listen,Friend,Glove,Crew,Exit};
inline constexpr int CueMs(Event E)
{
    switch (E)
    {
    case Event::Arrival:return 800;   // выключение зажигания
    case Event::Ring:case Event::Spare:case Event::Coin:return 400;
    case Event::Return:return 1500;   // кольцо у Мамы
    case Event::Roll:case Event::Listen:return 1000;
    case Event::Miss:return 250;
    case Event::Friend:case Event::Glove:return 1600;
    case Event::Crew:return 2400;
    case Event::Exit:return 850;
    }
    return -1;
}
inline constexpr int SpinEndMs=2800,FirstTapMs=3000,SecondTapMs=3500;
}
