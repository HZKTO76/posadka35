// №60. Стерео PCM16 48 кГц. В паузах ввода очередь не зацикливается.
#pragma once
#include "PosadkaSuiteRun.h"
#include "PosadkaWardSound.h"
#include "PosadkaMarketSound.h"

namespace PosadkaSuite::Foley
{
inline constexpr int BeatMs=2400;
namespace Detail
{
namespace Cafe=PosadkaCafe::WindowSound;
using Cafe::Air;
using Cafe::Add;
using Cafe::Ms;
using Cafe::Noise;
using Cafe::Pcm;
using Cafe::Rate;
using Cafe::Soft;
using Cafe::Tau;
using PosadkaWard::Corridor::Fabric;
using PosadkaMarket::Foley::Detail::Tap;

// В холле слышны двери и вентилятор, в номере — только отдалённая
// улица за стеклом и дрожь вытяжки. Низкий фон интерполируем с 8 кГц.
inline Pcm Ambience(const Take& V)
{
    const int Seed=10037*int(V.Now);
    const bool Night=V.InRoom();
    const int Length=V.Parts()*BeatMs*Ms;
    Pcm Out(2*Length);
    Air Vent,Glass,Street;
    double Left=0.,Right=0.;
    for (int I=0;I<Length-8*Ms;I+=6)
    {
        const double Fade=Soft(I,61*Ms)*Soft(Length-8*Ms-I,215*Ms);
        const double Road=Street.Band(Noise(I+Seed),.008,.19);
        const double Fan=Vent.Band(Noise(7513+Seed+I),.04,.44);
        const double Pass=Night ? Glass.Band(Road,.01,.16):Road;
        const double Hum=std::sin(99.8*Tau*I/Rate);
        const double A=Fade*(Night ? 1170.*Pass+137.*Fan:1070.*Pass+313.*Fan+81.*Hum);
        const double B=Fade*(Night ? 549.*Pass+230.*Fan:523.*Pass+711.*Fan+46.*Hum);
        for (int N=0;N<6;++N)
        {
            Out[2*(I+N)]=Add(0,Left+(A-Left)*N/6.);
            Out[2*(I+N)+1]=Add(0,Right+(B-Right)*N/6.);
        }
        Left=A;Right=B;
    }
    return Out;
}

// Прокат чемодана по стыкам плит. Два колеса ударяют с небольшой задержкой.
inline void Wheels(Pcm& Out)
{
    for (int I=0;I<6;++I)
    {
        const int Start=90+278*I+4*I*I;
        const double Side=-.86+.22*I,Gain=.18-.016*I;
        Tap(Out,Start,Side,Gain,143.);
        Tap(Out,Start+44+I,Side,Gain*.74,186.);
    }
    Cafe::Place(Out,45,2070,-.48,[Roll=Air{}](int N) mutable
    {
        return 1190.*Roll.Band(Noise(N),.01,.16)*Soft(N,165*Ms)*Soft(2070*Ms-N,893*Ms);
    });
}

// Считыватель у стойки, затем тихий щелчок реле.
inline void Reader(Pcm& Out,bool Accepted)
{
    const int Span=Accepted ? 82:236;
    Cafe::Place(Out,300,Span,.08,[=](int N)
    {
        const double A=Tau*(Accepted ? 1771.:734.)*N/Rate;
        return 2910.*Soft(N,5*Ms)*Soft(Span*Ms-N,11*Ms)*(std::sin(A)+.125*std::sin(3.*A));
    });
    Tap(Out,313+Span,.09,.22,793.);
}

inline void Card(Pcm& Out,double Side)
{
    Fabric(Out,230,574,Side,2440.);
    Tap(Out,740,Side,.46,457.);
    Cafe::Place(Out,800,1000,Side,[Slide=Air{},Edge=Air{}](int N) mutable
    {
        const double Load=Soft(N,372*Ms)*Soft(1000*Ms-N,445*Ms);
        const double Fibre=Edge.Band(Noise(N+6785),.002,.019);
        return Load*(2380.+11350.*std::abs(Fibre))*Slide.Band(Noise(N),.18,.73);
    });
    Tap(Out,1800,Side,.27,498.);
    Fabric(Out,1890,420,Side,1680.);
}

// Глухой стук по дереву и короткое отражение от изголовья.
inline void Knock(Pcm& Out,int At,double Force)
{
    Tap(Out,At,-.59,Force,208.);
    Tap(Out,At+21,.42,Force*.14,208.);
}

// Сообщения остаются текстом. Телефон вибрирует на столе,
// мотор набирает ход и на сбросе оборотов стучит о стол рамкой.
inline void Message(Pcm& Out,int At,double Side)
{
    Tap(Out,At,Side,.32,768.);
    Cafe::Place(Out,At+109,224,Side,[Angle=0.,Edge=Air{}](int N) mutable
    {
        const double Speed=Soft(N,46*Ms)*Soft(224*Ms-N,91*Ms);
        Angle+=Tau*(93.+82.*Speed)/Rate;
        const double Rattle=Edge.Band(Noise(N),.16,.82);
        return Speed*(2460.*std::sin(Angle)+1080.*std::sin(2.*Angle)+
            1930.*Rattle*std::max(0.,-std::cos(Angle)));
    });
}
}

inline std::vector<int16_t> Sound(const Take& V)
{
    using namespace Detail;
    if (!V.Parts()) return {};
    auto Out=Ambience(V);
    switch (V.Now)
    {
    case Phase::Entry:
        Wheels(Out);
        Fabric(Out,2550,627,.45,2400.);
        Fabric(Out,4850,430,-.37,2120.);
        break;
    case Phase::Wrong:
        Reader(Out,false);
        Fabric(Out,915,585,V.Utug ? -.43:.43,3640.);
        break;
    case Phase::Card:
        Card(Out,V.Utug ? -.55:.55);
        break;
    case Phase::Answer:
        Reader(Out,true);
        Fabric(Out,2010,731,.38,3080.);
        Fabric(Out,4990,479,-.45,2790.);
        break;
    case Phase::Night:
    case Phase::Support:
    case Phase::Review:
        if (V.Pick==2)
        {
            for (int I=0;I<V.Parts();++I)
            {
                const double Side=V.Say(I).Actor==Voice::Utug ? -.49:.49;
                if (V.Now==Phase::Support && !I)
                {
                    if (V.Helped) {Message(Out,0,Side);Message(Out,800,Side);}
                }
                else Message(Out,BeatMs*I+620,Side);
            }
        }
        else if (V.Now==Phase::Support)
        {
            if (V.Helped) {Knock(Out,0,.76);Knock(Out,800,.58);}
            Fabric(Out,2504,776,.54,V.Helped ? 3910.:2160.);
        }
        else
        {
            Fabric(Out,613,438,.38,2650.);
            Fabric(Out,2791,810,-.53,2280.);
        }
        break;
    default:break;
    }
    return Out;
}
}
