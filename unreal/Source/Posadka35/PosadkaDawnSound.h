// №28. «До первых петухов». Предметные шумы без музыки и речи, PCM16 LR 48 кГц.
#pragma once
#include "PosadkaStarletSound.h"
#include "PosadkaBulletinSound.h"

namespace PosadkaDawn::Foley
{
enum class Event { Knock, Paper, Fare, Foundry, Speaker, Bird, Record, Answer };

namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaEncore::Detail::Strike;
using PosadkaStarlet::Foley::Detail::Click;
using PosadkaWard::Corridor::Material;
using PosadkaWard::Corridor::Fabric;

inline Pcm Room(int Length)
{
    Pcm Out(2*Ms*Length);
    // Под комнатой ещё работает прачечная.
    Place(Out,1,Length-3,-.4,[=,Floor=Air{}](int N) mutable
    {
        const double Fan=Floor.Band(Noise(N+17060),.004,.074);
        return Soft(N,91*Ms)*Soft(Length*Ms-N,124*Ms)*
            (402.*Fan+88.*std::sin(Tau*99.83*N/Rate));
    });
    return Out;
}

inline Pcm Pair(bool Reply)
{
    auto Out=Room(Reply ? 1100:2350);
    // От двери к изголовью. Интервал из №21 сохраняется, дверь гудит
    // дольше, а на тумбочке сухой удар пальцев и шелест рукава.
    const int First=Reply ? 180:260;
    const double Side=Reply ? .43:-.64;
    std::array<float,235*Ms> Wood{};
    Strike(Wood,0,Reply ? 248.:141.,Reply ? .021:.045,4900.);
    Strike(Wood,0,Reply ? 586.:343.,.029,2910.);
    Strike(Wood,0,Reply ? 1447.:921.,.009,1770.);
    for (int At:{First,First+280})
    {
        const double Gain=(Reply ? .84:1.)*(First==At ? 1.:.83);
        Place(Out,At,235,Side,[&](int N)
        {
            return Gain*(Wood[N]+2180.*Impulses::At(Material().Latch,N));
        });
        Place(Out,At+22,235,-Side,[&](int N){return .19*Gain*Wood[N];});
    }
    if (Reply)
    {
        Fabric(Out,9,264,.48,2310.);
        Fabric(Out,574,389,.34,1730.);
    }
    else
    {
        Click(Out,1110,-.65,4120.,Material().Latch);
        Click(Out,1184,-.59,2630.,Material().Sheet);
        Place(Out,1220,728,-.55,[Pin=Air{}](int N) mutable
        {
            const double T=double(N)/Rate;
            return Soft(N,87*Ms)*Soft(728*Ms-N,369*Ms)*
                (2260.*Pin.Band(Noise(541+N),.045,.38)+1030.*std::sin(Tau*T*(762.-248.*T)));
        });
        Fabric(Out,1582,671,-.33,2650.);
    }
    return Out;
}

// Короткие высокие щелчки на сгибах бумаги, отдельный шорох каждого края.
inline void Fold(Pcm& Out,int At,int Span,double Pan,double Gain)
{
    Place(Out,At,Span,Pan,[=,Crease=Air{}](int N) mutable
    {
        const double Edge=Crease.Band(Noise(N+172*At),.17,.82);
        return Gain*Soft(N,Span*Ms/5)*Soft(Span*Ms-N,Span*Ms/2)*Edge*
            (2850.+930.*std::sin(N*.0057)+465.*std::sin(N*.0143));
    });
    for (int I=0;I<13;++I)
    {
        const int Delay=At+int((Span-25)*(.49+.47*Noise(I+At)));
        Place(Out,Delay,24,Pan+.09*Noise(81+I),[=](int N)
        {
            return Gain*2390.*Impulses::At(Material().Sheet,N*2)*Soft(24*Ms-N,12*Ms);
        });
    }
}

inline Pcm Pharmacy()
{
    auto Out=Room(1900);
    Fold(Out,21,486,-.54,1.13);
    Fold(Out,302,525,-.09,1.32);
    Fold(Out,806,251,.36,.92);
    // Блистер выгибается, таблетка перекатывается в соседней ячейке.
    for (int At:{1134,1192,1371,1389,1587})
    {
        Click(Out,At,.44,3190.,Material().Latch);
        Place(Out,At+11,95,.51,[](int N)
        {
            return (3760.*std::sin(Tau*1732.*N/Rate)+1770.*Noise(N+571))*std::exp(-N/432.);
        });
    }
    return Out;
}

inline Pcm Box(bool Keys)
{
    auto Out=Room(Keys ? 2100:2200);
    // Гофрокартон. Клапаны коробки под динамик трутся друг о друга.
    Place(Out,133,385,-.25,[=,BoxAir=Air{}](int N) mutable
    {
        const double T=double(N)/Rate;
        return std::exp(-T/.042)*(5100.*std::sin(Tau*T*(Keys ? 88.:152.))+
            2620.*std::sin(Tau*T*277.)+6200.*BoxAir.Band(Noise(N),.014,.28));
    });
    Place(Out,281,584,-.54,[Edge=Air{}](int N) mutable
    {
        const double Friction=Edge.Band(Noise(921+N),.036,.49);
        return Soft(N,41*Ms)*Soft(584*Ms-N,261*Ms)*(3080.+1190.*std::sin(N*.012))*Friction;
    });
    if (Keys)
    {
        // Связка выскальзывает на крышку. Сталь звенит поверх глухой коробки.
        Click(Out,903,.49,4760.,Material().Sheet);
        for (int At:{924,966,1093,1119,1170,1385,1593})
            Click(Out,At,.54,5840.+750.*Noise(At),Material().Steel);
        Fabric(Out,1684,329,.39,2830.);
    }
    else
    {
        // Банкноты отсчитаны по одной и скользят по столу в сторону Данка.
        for (int At:{852,1081,1261,1458})
            Fold(Out,At,143,.47-(At-852)*.0006,1.34);
        Fabric(Out,1577,549,-.41,3810.);
        Click(Out,1660,-.28,2930.,Material().Sheet);
    }
    return Out;
}

inline Pcm Note()
{
    auto Out=Room(2300);
    // Девятка у проходной. В комнате дольше слышно отражение от двора.
    Pcm Bus(2*820*Ms);
    for (int Ch:{0,1})
    {
        PosadkaBulletin::Foley::Detail::Horn(Bus,240,Ch,false);
        PosadkaBulletin::Foley::Detail::Horn(Bus,530,Ch,true);
    }
    for (int At:{0,103,168})
    {
        const double Gain=At==0 ? .59:At==103 ? .21:.086;
        Place(Out,At,820,At==103 ? -.49:.67,[&,Gain,Pane=0.](int N) mutable
        {
            Pane+=.097*(.5*(Bus[2*N]+Bus[2*N+1])-Pane);
            return Pane*Gain;
        });
    }
    Fold(Out,969,376,-.41,1.04);
    Fold(Out,1294,516,-.06,1.22);
    Fold(Out,1827,329,.31,.74);
    return Out;
}

inline Pcm Close(bool Bronze)
{
    auto Out=Room(Bronze ? 950:1000);
    if (Bronze)
    {
        // Та же бронзовая птица из №24, на этот раз на жёсткой столешнице.
        PosadkaStarlet::Foley::Detail::Cast(Out,false);
        Click(Out,241,.3,2240.,Material().Sheet);
    }
    else
    {
        Click(Out,50,.26,5140.,Material().Latch);
        Click(Out,81,.29,1940.,Material().Sheet);
        Place(Out,360,520,-.32,[Breath=Air{},Airway=Air{}](int N) mutable
        {
            const double Flow=Breath.Band(Noise(N+7051),.022,.174);
            const double Lip=Airway.Band(Noise(N+928),.14,.45);
            return Soft(N,182*Ms)*Soft(520*Ms-N,207*Ms)*(4820.*Flow+1080.*Lip);
        });
    }
    return Out;
}
}

inline std::vector<int16_t> Sound(Event Cue)
{
    switch (Cue)
    {
    case Event::Knock:case Event::Answer:return Detail::Pair(Cue==Event::Answer);
    case Event::Paper:return Detail::Pharmacy();
    case Event::Fare:case Event::Speaker:return Detail::Box(Cue==Event::Speaker);
    case Event::Foundry:return Detail::Note();
    case Event::Bird:case Event::Record:return Detail::Close(Cue==Event::Bird);
    default:return {};
    }
}
}
