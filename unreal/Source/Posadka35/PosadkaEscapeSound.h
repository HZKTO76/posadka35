// №58 «Город слышит». Шумы внутри салона. Двигателем и сиренами
// управляют реальные участники погони. Стерео PCM16 48 кГц.
#pragma once
#include "PosadkaEscapeCues.h"
#include "PosadkaBankYardSound.h"

namespace PosadkaEscape::Foley
{
namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaSoundcheck::Foley::Detail::Click;
using PosadkaWard::Corridor::Fabric;
using PosadkaWard::Corridor::Material;

// Фиксатор ремня, движение ленты через щель и короткий ответ катушки.
// Звук складывается относительно места, где человек сидит теперь.
inline void Seat(Pcm& Out,int At,double Side)
{
    Click(Out,At,Side,4120.);
    Place(Out,At+41,563,Side,[=,Tape=Air{}](int N) mutable
    {
        const double Friction=Tape.Band(Noise(N+At*437),.19,.81);
        const double Envelope=Soft(N,59*Ms)*Soft(563*Ms-N,173*Ms);
        return 2670.*Envelope*Friction;
    });
    Click(Out,At+589,Side,5870.);
    Click(Out,At+608,Side,3110.);
}

// Тихий стук в стекло водительской двери. Второй контакт короче,
// отклик правой двери проходит через салон.
inline void Knock(Pcm& Out,int At,double Gain)
{
    Place(Out,At,169,-.87,[=](int N)
    {
        const double T=double(N)/Rate,A=Tau*T;
        return Gain*((5320.*std::sin(A*252.)+2180.*std::sin(A*678.))*std::exp(-T/.017)+
            3410.*Impulses::At(Material().Latch,N));
    });
    Click(Out,At+17,.39,1190.*Gain);
}

inline void BeltPull(Pcm& Out,double Side)
{
    Fabric(Out,48,526,Side,4150.);
    Click(Out,198,Side,3740.);
    Click(Out,242,Side,2130.);
}
}

inline std::vector<int16_t> Sound(Event E,bool UtugDrives)
{
    using namespace Detail;
    const auto Role=Say(E).Role;
    if (Role==Voice::None) return {};
    static_assert(DurationMs==PosadkaBankYard::DurationMs);
    Pcm Out(DurationMs*Ms*2);
    PosadkaBankYard::Foley::Detail::Doors(Out,58131*int(E));
    const double Tsarev=UtugDrives ? .52:-.52;
    switch (E)
    {
    case Event::Start:
        Fabric(Out,41,616,Tsarev,3730.);
        Seat(Out,188,Tsarev);
        break;
    case Event::Keys:
        Fabric(Out,72,711,-Tsarev,4640.);
        for (int At:{153,198,268})
            Place(Out,At,86,-.17,[=](int N)
            {
                return (At==153 ? 5430.:2910.)*Impulses::At(Material().Steel,N);
            });
        break;
    case Event::Witness:
    case Event::All:
        Fabric(Out,75,801,-Tsarev,E==Event::All ? 5180.:3410.);
        Click(Out,144,-Tsarev,3120.);
        if (E==Event::All) BeltPull(Out,-Tsarev);
        break;
    case Event::Yard:
    case Event::Bypass:
        // Палец на стекле указывает один из дворов.
        Click(Out,136,-Tsarev,3220.);
        Click(Out,E==Event::Yard ? 332:517,-Tsarev,2560.);
        Fabric(Out,33,606,-Tsarev,2860.);
        break;
    case Event::Near:
        Click(Out,98,-Tsarev,3510.);
        Fabric(Out,144,518,-Tsarev,3750.);
        break;
    case Event::Seen:
    case Event::Slow:
    case Event::Found:
        BeltPull(Out,E==Event::Slow ? -Tsarev:Tsarev);
        break;
    case Event::Switch:
        Seat(Out,68,-.59);
        Seat(Out,409,.59);
        Fabric(Out,292,686,.53,3010.);
        break;
    case Event::Lost:
        Fabric(Out,98,961,Tsarev,4140.);
        Click(Out,439,Tsarev,2530.);
        break;
    case Event::Clear:
        Fabric(Out,99,696,Tsarev,2730.);
        Click(Out,911,Tsarev,2740.);
        break;
    case Event::Arrive:
        Knock(Out,37,.97);
        Knock(Out,212,.74);
        break;
    default:break;
    }
    return Out;
}

// Для изолированного прослушивания предполагаем штатную передачу руля.
// В игре и для потери контакта на маршруте передаём фактического водителя.
inline std::vector<int16_t> Sound(Event E){return Sound(E,E>=Event::Switch);}
}
