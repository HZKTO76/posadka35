// №23–24. Стерео PCM16, 48 кГц. Звуки предметов в «Старлете», без реплик и музыки.
#pragma once
#include "PosadkaWardSound.h"

namespace PosadkaStarlet::Foley
{
enum class Event { Bell, Repair, Bandage, Key, Knock, Answer, Zip, Bronze, Disk, Record, Hush };

namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaEncore::Detail::Strike;
using PosadkaWard::Corridor::Material;
using PosadkaWard::Corridor::Fabric;
using PosadkaWard::Corridor::Rail;

inline void Click(Pcm& Out,int At,double Side,double Level,const Impulses::Tail& Metal)
{
    Place(Out,At,90,Side,[&](int N){return Level*Impulses::At(Metal,N);});
}

// Стойка администратора и основание статуэтки. У звонка два близких
// резонанса, у бронзы глухой удар через подкладку и касание края стола.
inline void Cast(Pcm& Out,bool Bell)
{
    std::array<float,540*Ms> Body{};
    if (Bell)
    {
        Click(Out,27,.36,3800.,Material().Latch);
        Strike(Body,0,2437,.127,4090.);
        Strike(Body,0,2443,.145,2540.);
        Strike(Body,0,4885,.063,2440.);
        Strike(Body,0,6932,.041,1310.);
        Click(Out,132,.4,2230.,Material().Steel);
    }
    else
    {
        Fabric(Out,18,390,-.42,5530.);
        Strike(Body,0,98,.043,4680.);
        Strike(Body,0,182,.037,3410.);
        Strike(Body,6*Ms,897,.083,2930.);
        Strike(Body,84*Ms,1734,.095,2250.);
        Click(Out,324,.09,3070.,Material().Sheet);
    }
    const int At=Bell ? 45:240;
    Place(Out,At,540,.29,[&](int N){return Body[N];});
    Place(Out,At+29,540,-.68,[&](int N){return .23*Body[N];});
}

inline void Switch(Pcm& Out)
{
    // Контакт дребезжит, плафон загорается со второй попытки.
    Click(Out,27,.63,5140.,Material().Latch);
    Click(Out,45,.64,3840.,Material().Sheet);
    Click(Out,237,-.36,4510.,Material().Steel);
    Place(Out,68,921,-.38,[Buzz=Air{}](int N) mutable
    {
        const double A=Tau*100.1*N/Rate;
        const double Gain=Soft(N,3*Ms)*Soft(94*Ms-N,24*Ms)+Soft(N-176*Ms,28*Ms);
        return Gain*Soft(921*Ms-N,170*Ms)*(890.*std::sin(A)+527.*std::sin(A*2.01)+
            1940.*Buzz.Band(Noise(N),.016,.29));
    });
}

inline void Gauze(Pcm& Out)
{
    Fabric(Out,8,578,-.52,4730.);
    Place(Out,305,299,-.23,[Rip=Air{}](int N) mutable
    {
        const double Threads=Rip.Band(Noise(223+N),.22,.86);
        return 7430.*Threads*Soft(N,68*Ms)*(.78+.24*std::sin(N*.077+Noise(N)));
    });
    Click(Out,598,-.07,3910.,Material().Sheet);
    Fabric(Out,590,270,.32,4970.);
}

inline void Slider(Pcm& Out)
{
    Click(Out,25,-.7,4520.,Material().Steel);
    Fabric(Out,31,691,-.15,3970.);
    int At=108;
    for (int I=0;I<49;++I)
    {
        // Отдельные зубцы. Бегунок сначала разгоняется, у края замедляется.
        const double X=I/48.;
        Click(Out,At,X*1.32-.61,2630.+640.*Noise(I),Material().Latch);
        At+=int(7.+64.*(X-.5)*(X-.5)+Noise(537+I));
    }
    Click(Out,At,.71,5170.,Material().Sheet);
    Click(Out,At+29,.68,2640.,Material().Steel);
}

inline void Take(Pcm& Out)
{
    // Утопили клавишу диктофона, короткий писк, отпустили.
    Click(Out,28,-.27,4910.,Material().Latch);
    Click(Out,47,-.21,2450.,Material().Sheet);
    Place(Out,122,92,-.05,[](int N)
    {
        return 2520.*Soft(N,2*Ms)*std::sin(1820.*Tau*N/Rate);
    });
    Click(Out,294,-.19,2610.,Material().Latch);
    Fabric(Out,320,215,.14,2370.);
}

inline Pcm Render(Event Cue)
{
    // Place добавляет задержку дальнего уха до 25 отсчётов. Буфер имеет
    // запас до 1,2 сек, после последнего отражения хвост убираем.
    Pcm Out(2*1200*Ms);
    const auto& M=Material();
    int End=0;
    switch (Cue)
    {
    case Event::Bell: Cast(Out,true); End=632; break;
    case Event::Repair: Switch(Out); End=1000; break;
    case Event::Bandage: Gauze(Out); End=880; break;
    case Event::Key:
        Click(Out,32,.57,3690.,M.Sheet);
        for (int At:{39,78,92,163,206,347,379,401,457})
            Click(Out,At,.59-At*.002,5170.+1170.*Noise(At),M.Steel);
        Click(Out,340,-.1,4720.,M.Latch);
        End=555;
        break;
    case Event::Knock:
    case Event::Answer:
    {
        const bool Reply=Cue==Event::Answer;
        const double Side=Reply ? -.66:.69;
        Rail(Out,35,Side,Reply ? .55:.92);
        Rail(Out,315,Side,Reply ? .74:.61);
        if (Reply) Fabric(Out,14,561,Side,740.);
        End=610;
        break;
    }
    case Event::Zip: Slider(Out); End=860; break;
    case Event::Bronze: Cast(Out,false); End=830; break;
    case Event::Disk:
        // Защёлка футляра и короткий скользящий звук с края диска.
        Click(Out,16,-.39,3790.,M.Latch);
        Click(Out,54,-.37,4510.,M.Sheet);
        Place(Out,86,451,.14,[Rub=Air{}](int N) mutable
        {
            const double T=double(N)/Rate;
            return Soft(N,15*Ms)*Soft(451*Ms-N,126*Ms)*
                (1510.*std::sin(Tau*T*(1730.-960.*T))+2820.*Rub.Band(Noise(N),.13,.51));
        });
        Click(Out,480,.31,4480.,M.Latch);
        Click(Out,528,.28,2950.,M.Sheet);
        End=640;
        break;
    case Event::Record: Take(Out); End=555; break;
    case Event::Hush:
        Fabric(Out,9,317,.57,6240.);
        Place(Out,173,840,.29,[Wind=Air{}](int N) mutable
        {
            return 6810.*Soft(N,182*Ms)*Soft(840*Ms-N,525*Ms)*Wind.Band(Noise(N),.012,.119);
        });
        End=1030;
        break;
    default: return {};
    }
    Out.resize(2*End*Ms);
    return Out;
}
}

inline std::vector<int16_t> Sound(Event Cue) {return Detail::Render(Cue);}
}
