// №53 «Низко пошёл». Салон Читырки, стерео PCM16 48 кГц.
// Двигатель, общие звуки движения и удары по кузову остаются у автомобиля.
#pragma once
#include "PosadkaBankYardCues.h"
#include "PosadkaSoundcheckSound.h"

namespace PosadkaBankYard::Foley
{
namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaSoundcheck::Foley::Detail::Click;
using PosadkaWard::Corridor::Material;
using PosadkaWard::Corridor::Fabric;

// Раздельные дребезжания обшивки двух дверей. Общий низ закрытого салона.
inline void Doors(Pcm& Out,int Seed)
{
    Air Door[2],Room;
    double Previous[2]{};
    for (int I=0;I<DurationMs*Ms;I+=6)
    {
        const double Env=Soft(I,78*Ms)*Soft(DurationMs*Ms-I-6,128*Ms);
        const double Inside=Room.Band(Noise(I+Seed),.027,.173);
        for (int K:{0,1})
        {
            const double Glass=Door[K].Band(Noise(I+8171+K*7301+Seed),.102,.43);
            const double Next=Env*(891.*Inside+501.*Glass);
            for (int J=0;J<6;++J)
                Out[2*(I+J)+K]=int16_t(Previous[K]+(Next-Previous[K])*(J+1)/6.);
            Previous[K]=Next;
        }
    }
}

// Щебень ударяет изнутри по подкрылку и пересыпается в колее.
// Без звука контакта порога — предупреждение предшествует повреждению.
inline void Gravel(Pcm& Out,int At,double Pan,double Level)
{
    Place(Out,At,360,Pan,[=,Dirt=Air{}](int I) mutable
    {
        const double Dust=Dirt.Band(Noise(I+At*457),.06,.53);
        const double Pulse=Soft(I,31*Ms)*Soft(360*Ms-I,299*Ms);
        const auto& Sheet=Material().Sheet;
        return Level*(3640.*Dust*Pulse+3890.*Impulses::At(Sheet,I-37*Ms)+
            3180.*Impulses::At(Sheet,I-99*Ms)+1580.*Impulses::At(Sheet,I-173*Ms));
    });
}

// Короткая вибрация телефона на пластике у пассажира.
inline void Pocket(Pcm& Out)
{
    Place(Out,14,162,.41,[Rub=Air{}](int I) mutable
    {
        const double Envelope=Soft(I,28*Ms)*Soft(162*Ms-I,54*Ms);
        const double A=Tau*154.*I/Rate;
        return Envelope*(1970.*std::sin(A)+930.*std::sin(2.*A)+1420.*Rub.Band(Noise(I),.05,.66));
    });
}
}

inline std::vector<int16_t> Sound(Event E)
{
    using namespace Detail;
    if (Say(E).Role==Voice::None) return {};
    Pcm Out(DurationMs*Ms*2);
    Doors(Out,int(E)*83017);
    switch (E)
    {
    case Event::Start:
        Fabric(Out,35,410,.56,2810.);
        Click(Out,339,.38,5580.);
        break;
    case Event::MissingSub:
    case Event::Live:
        // В обоих вариантах сохранился ящик с ключами. В залоге он молчит.
        for (int At:{383,444,521})
            Place(Out,At,259,-.16,[=](int I)
            {
                const double Gain=At==383 ? 1.:At==444 ? .79:.42;
                return Gain*5830.*Impulses::At(Material().Steel,I);
            });
        break;
    case Event::MissingKit:
        Fabric(Out,541,612,-.59,2590.);
        break;
    case Event::Fork:
        // Отбойный молоток слышен сквозь правое стекло.
        for (int I=0;I<9;++I)
            Place(Out,94+68*I+(I%3)*3,102,.74,[I](int J)
            {
                return 3130.*Impulses::At(Material().Latch,J)+
                    2480.*Impulses::At(Material().Sheet,J-90-I*3);
            });
        break;
    case Event::Raise:
        Click(Out,83,-.35,4820.);
        Place(Out,147,857,-.22,[Valve=Air{}](int I) mutable
        {
            const double Pressure=Soft(I,43*Ms)*Soft(857*Ms-I,561*Ms);
            return 3310.*Pressure*Valve.Band(Noise(I+53111),.063,.47);
        });
        Click(Out,993,-.35,3360.);
        break;
    case Event::Bypass:
        // Щелчок рычага и два такта автомобильного реле слева от водителя.
        Click(Out,58,-.7,5050.);
        for (int I=0;I<4;++I) Click(Out,111+I*343,-.55,I%2 ? 3540.:4950.);
        break;
    case Event::TooLow:
        Fabric(Out,19,276,.54,2960.);
        break;
    case Event::Slow:
        Gravel(Out,39,-.55,.71);
        break;
    case Event::Pass:
        Gravel(Out,21,-.4,.88);
        Gravel(Out,74,.52,.63);
        break;
    case Event::Call:
        Pocket(Out);
        Click(Out,194,.41,3620.);
        break;
    case Event::NoCall:
        Fabric(Out,54,441,.21,2430.);
        break;
    case Event::Arrive:
        Fabric(Out,103,508,.55,2330.);
        Click(Out,675,.48,4830.);
        break;
    default:break;
    }
    return Out;
}
}
