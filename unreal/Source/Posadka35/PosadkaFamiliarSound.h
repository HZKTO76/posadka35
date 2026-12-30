// №32 «Знакомый звон». Предметы в машине и звуки на другом конце линии, PCM16 LR, 48 кГц.
#pragma once
#include "PosadkaStarletSound.h"

namespace PosadkaFamiliar::Foley
{
enum class Event { Ring, Lift, Knock, Bus, Wheels, Laundry, Static, Hangup };

namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaWard::Corridor::Material;
using PosadkaWard::Corridor::Fabric;
using PosadkaStarlet::Foley::Detail::Click;

inline Pcm Vibrate()
{
    Pcm Out(2*1400*Ms);
    // Эксцентрик набирает обороты. На пике корпус задевает край полки.
    for (int At:{19,701})
    {
        Place(Out,At,533,.36,[=,Spin=0.,Shelf=Air{}](int N) mutable
        {
            const double Load=Soft(N,93*Ms)*Soft(533*Ms-N,116*Ms);
            Spin+=Tau*(98.+63.*Load+1.8*std::sin(.0012*N))/Rate;
            const double Rattle=std::max(0.,Load*std::sin(Spin)-.68);
            return Load*Load*(1430.*std::sin(Spin)+1150.*std::sin(2.*Spin))+
                13500.*Rattle*Shelf.Band(Noise(At+N),.082,.62);
        });
    }
    return Out;
}

// Костяшка об обшивку, стык под тележкой и люк машины различаются
// резонансом корпуса и шумом контакта. Металл дольше звенит после удара.
inline void StrikeBody(Pcm& Out,int At,double Pan,double Hz,double Gain,bool Metal)
{
    Place(Out,At,246,Pan,[=,Contact=Air{}](int N) mutable
    {
        const double Phase=Tau*Hz*N/Rate;
        const double Hit=Contact.Band(Noise(At+N),.032,Metal ? .73:.29);
        return Gain*(7900.*Hit*std::exp(-N/306.)+5760.*std::sin(Phase)*std::exp(-N/1510.)+
            2010.*std::sin(Phase*2.94)*std::exp(-N/(Metal ? 2350.:740.)));
    });
}

inline Pcm Honk()
{
    Pcm Out(2*800*Ms);
    // Два коротких нажатия. Две мембраны через узкую полосу динамика.
    for (int At:{35,389})
    {
        Place(Out,At,245,.19,[=,Speaker=Air{}](int N) mutable
        {
            const double Gate=Soft(N,24*Ms)*Soft(245*Ms-N,63*Ms);
            const double Phase=Tau*N/Rate;
            const double Horn=std::sin(367.*Phase)+.77*std::sin(431.*Phase)+
                .37*std::sin(734.*Phase)+.19*Noise(N+At);
            return Gate*2650.*Speaker.Band(Horn,.028,.23);
        });
    }
    return Out;
}

inline Pcm Railcar()
{
    Pcm Out(2*1300*Ms);
    Place(Out,9,1230,.19,[Track=Air{}](int N) mutable
    {
        return 3030.*Track.Band(Noise(N),.011,.12)*Soft(N,75*Ms)*Soft(1230*Ms-N,186*Ms);
    });
    for (int At:{33,677})
    {
        StrikeBody(Out,At,.19,181.,.91,true);
        StrikeBody(Out,At+133,.19,198.,.72,true);
    }
    return Out;
}

inline Pcm Drum()
{
    Pcm Out(2*1500*Ms);
    StrikeBody(Out,23,.19,127.,.89,true);
    Click(Out,66,.19,5740.,Material().Latch);
    Click(Out,249,.19,3350.,Material().Latch);
    // Сработал замок. Ткань раз в оборот падает на стенку барабана.
    Place(Out,294,1167,.19,[Turns=0.,Motor=0.,Load=Air{}](int N) mutable
    {
        const double Speed=Soft(N,817*Ms);
        Turns+=Tau*(1.1+2.4*Speed)/Rate;
        Motor+=Tau*(183.+204.*Speed)/Rate;
        const double Roll=1.+.62*std::sin(Turns);
        return Soft(N,89*Ms)*Soft(1167*Ms-N,254*Ms)*Roll*
            (805.*std::sin(Motor)+3200.*Load.Band(Noise(N+606),.012,.18));
    });
    return Out;
}
}

inline std::vector<int16_t> Sound(Event Cue)
{
    using namespace Detail;
    switch (Cue)
    {
    case Event::Ring:return Vibrate();
    case Event::Lift:
    {
        Pcm Out(2*460*Ms);
        Fabric(Out,11,317,.31,4210.);
        Click(Out,98,.33,5920.,Material().Sheet);
        Click(Out,246,.19,4800.,Material().Latch);
        return Out;
    }
    case Event::Knock:
    {
        Pcm Out(2*800*Ms);
        StrikeBody(Out,44,-.33,242.,.83,false);
        StrikeBody(Out,524,-.33,234.,1.,false);
        return Out;
    }
    case Event::Bus:return Honk();
    case Event::Wheels:return Railcar();
    case Event::Laundry:return Drum();
    case Event::Static:
    {
        Pcm Out(2*660*Ms);
        for (int At:{14,355})
            Place(Out,At,228,.19,[=,Line=Air{}](int N) mutable
            {
                return 7900.*Line.Band(Noise(N+At),.077,.44)*Soft(N,7*Ms)*Soft(228*Ms-N,66*Ms);
            });
        return Out;
    }
    case Event::Hangup:
    {
        Pcm Out(2*600*Ms);
        Click(Out,18,.19,4460.,Material().Latch);
        Place(Out,47,192,.19,[](int N)
        {
            return 2130.*Soft(N,6*Ms)*Soft(192*Ms-N,14*Ms)*std::sin(Tau*425.*N/Rate);
        });
        Fabric(Out,284,254,.34,3530.);
        Click(Out,411,.36,5610.,Material().Sheet);
        return Out;
    }
    default:return {};
    }
}
}
