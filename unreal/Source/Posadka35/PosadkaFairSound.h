// №31 «Касса на колёсах». Предметный звук, PCM16 LR, 48 кГц.
#pragma once
#include "PosadkaDawnSound.h"

namespace PosadkaFair::Foley
{
enum class Event { Arrival,Door,Stretcher,Bag,Relay,Good,Late,Clinic,Motel };

namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaWard::Corridor::Material;
using PosadkaWard::Corridor::Fabric;
using PosadkaWard::Corridor::Caster;
using PosadkaWard::Corridor::Rail;
using PosadkaWard::Corridor::Rubber;
using PosadkaStarlet::Foley::Detail::Click;
using PosadkaDawn::Foley::Detail::Fold;

// Удар через дно сумки. Пряжка при отскоке догоняет тяжёлый груз.
inline void Weight(Pcm& Out,int At,double Side,double Force)
{
    Place(Out,At,248,Side,[=,Body=Air{}](int N) mutable
    {
        const double Angle=Tau*N/Rate;
        return Force*((6810.*std::sin(93.*Angle)+2470.*std::sin(172.*Angle))*std::exp(-N/2010.)+
            4860.*Body.Band(Noise(N+At),.023,.39)*std::exp(-N/616.));
    });
    Click(Out,At+39,Side,4910.*Force,Material().Steel);
}

inline Pcm Stop()
{
    Pcm Out(2*2200*Ms);
    // Под колёсами гравий. Перебор оборотов сменяется неровным холостым
    // ходом, на ветру хлопает незакреплённый край тента у левого киоска.
    Place(Out,3,2150,.28,[Road=Air{},Phase=0.](int N) mutable
    {
        const double Speed=Soft(1320*Ms-N,1180*Ms);
        Phase+=Tau*(27.+34.*Speed+1.3*std::sin(N*.00024))/Rate;
        return Soft(N,82*Ms)*Soft(2150*Ms-N,309*Ms)*
            (Speed*4570.*Road.Band(Noise(7320+N),.018,.32)+
             (1.+Speed)*(552.*std::sin(3.*Phase)+318.*std::sin(5.*Phase)+163.*std::sin(7.*Phase)));
    });
    for (int I=0;I<57;++I)
    {
        const int At=68+I*(9+I/5);
        Click(Out,At,.58*Noise(I+351),(1610.-17.*I),Material().Sheet);
    }
    Rubber(Out,993,292,.59,.54);
    Caster(Out,1315,-.28,.43);
    Fabric(Out,1413,421,-.78,3720.);
    Fabric(Out,1749,317,-.78,2450.);
    Click(Out,1625,-.82,3150.,Material().Steel);
    return Out;
}

inline Pcm Open()
{
    Pcm Out(2*1100*Ms);
    Click(Out,23,-.66,7300.,Material().Latch);
    Click(Out,61,-.64,4390.,Material().Sheet);
    Rubber(Out,74,198,-.58,.48);
    // Воздух пошёл через приоткрытую дверь прежде, чем сработал упор.
    Place(Out,148,926,-.64,[Draft=Air{},Pin=0.](int N) mutable
    {
        const double Load=Soft(N,98*Ms)*Soft(682*Ms-N,260*Ms);
        Pin+=Tau*(213.+151.*Load+47.*std::sin(N*.0014))/Rate;
        return Load*774.*std::sin(Pin)+3910.*Draft.Band(Noise(N+3184),.009,.14)*
            Soft(N,300*Ms)*Soft(926*Ms-N,344*Ms);
    });
    Rail(Out,788,-.72,.85);
    return Out;
}

inline Pcm Patient()
{
    Pcm Out(2*2100*Ms);
    // Колёса передней и задней пары проходят полоз. За тихим выдохом
    // в салоне слышно, как поперечный ремень вытягивают из катушки.
    for (int At:{44,524})
    {
        Caster(Out,At,-.59,.73);
        Caster(Out,At+34,.49,.47);
    }
    Rubber(Out,277,176,.52,.44);
    Rail(Out,693,-.19,.63);
    Place(Out,786,785,-.37,[Breath=Air{}](int N) mutable
    {
        return 4700.*Breath.Band(Noise(N+1542),.028,.209)*Soft(N,97*Ms)*Soft(785*Ms-N,531*Ms);
    });
    Fabric(Out,1163,590,.69,3920.);
    for (int I=0;I<17;++I)
        Click(Out,1294+20*I,.57,1270.+260.*Noise(I),Material().Latch);
    Click(Out,1690,.53,9230.,Material().Latch);
    Click(Out,1729,.55,5520.,Material().Sheet);
    Fabric(Out,1764,262,.42,3560.);
    return Out;
}

inline Pcm Cash()
{
    Pcm Out(2*1200*Ms);
    // Пачки купюр в плотном брезенте. Ползунок замка доходит до упора.
    Fold(Out,21,249,-.38,1.12);
    Fold(Out,183,190,-.21,1.03);
    Fabric(Out,259,532,.12,3120.);
    for (int I=0;I<32;++I)
        Click(Out,327+I*11,I*.028-.37,2110.+680.*Noise(459+I),Material().Latch);
    Click(Out,688,.51,4760.,Material().Steel);
    Weight(Out,823,.48,.71);
    return Out;
}

inline void Chirp(Pcm& Out,int At,double Side,double Hz,double Gain)
{
    Place(Out,At,99,Side,[=](int N)
    {
        return Gain*Soft(N,3*Ms)*Soft(99*Ms-N,21*Ms)*std::sin(Tau*Hz*N/Rate);
    });
}

inline Pcm Intercom()
{
    Pcm Out(2*800*Ms);
    // Кнопка передачи, открытие шумоподавителя, подтверждение приёма.
    Click(Out,19,.54,5430.,Material().Latch);
    Place(Out,42,615,.42,[Radio=Air{}](int N) mutable
    {
        const double Gate=Soft(N,3*Ms)*Soft(615*Ms-N,19*Ms);
        const double Carrier=Soft(N-69*Ms,31*Ms)*Soft(558*Ms-N,46*Ms);
        return 6950.*Gate*(1.-.84*Carrier)*Radio.Band(Noise(N+811),.082,.42);
    });
    Chirp(Out,377,.42,1556.,2870.);
    Click(Out,672,.51,3890.,Material().Sheet);
    return Out;
}

inline Pcm Exchange(bool Caught)
{
    Pcm Out(2*Ms*(Caught ? 800:1100));
    if (Caught)
    {
        // Пряжку перехватили справа. Звон тут же приглушён ладонью.
        Click(Out,12,.68,6830.,Material().Steel);
        Fabric(Out,26,422,.57,5260.);
        Weight(Out,116,.64,.53);
        Click(Out,314,.61,7170.,Material().Latch);
        Fabric(Out,378,336,.43,3170.);
    }
    else
    {
        // Слева рука соскользнула с лямки, сумка стукнулась об порог.
        Fabric(Out,10,321,-.66,6270.);
        Rubber(Out,61,267,-.52,.63);
        Weight(Out,311,-.34,1.34);
        Weight(Out,461,-.19,.44);
        for (int At:{517,589,706,851})
            Click(Out,At,-.26,6800.*(1000-At)/510.,Material().Steel);
    }
    return Out;
}

inline Pcm Finish(bool Clinic)
{
    Pcm Out(2*2200*Ms);
    if (Clinic)
    {
        // У приёмного знакомый монитор из №21, носилки увозят вправо.
        Rail(Out,21,-.27,.74);
        Rubber(Out,182,283,-.19,.49);
        for (int I=0;I<3;++I)
        {
            Chirp(Out,287+739*I,-.63,1024.,1730.);
            Caster(Out,503+489*I,.18+.31*I,.71-.16*I);
            Caster(Out,541+489*I,.31+.32*I,.46-.11*I);
        }
    }
    else
    {
        // Стойка «Старлета». Через сумку на стол передаётся удар,
        // с той же стороны кладут ключ. В коридоре закрывается дверь.
        Weight(Out,31,.52,.89);
        Fabric(Out,239,484,.42,3170.);
        Keys(Out,Material(),671,true);
        Click(Out,1330,-.74,4620.,Material().Sheet);
        Rail(Out,1472,-.69,.59);
        Click(Out,1587,-.64,6400.,Material().Latch);
        Fabric(Out,1654,401,-.61,1710.);
    }
    return Out;
}
}

// Сигнал напарника на подходе к полусекундному окну. Короткие гудки
// Царёва заканчиваются у входа в зону. Длинный Утюга захватывает её край.
inline std::vector<int16_t> Handoff(bool Passenger,int Pilot,double Target)
{
    using namespace Detail;
    if ((Pilot!=1 && Pilot!=2) || !(Target>=1. && Target<=2.)) return {};
    auto P=Passenger ? Detail::Patient():Detail::Cash();
    const int Center=int(std::lround(Target*1000.));
    P.resize(std::max(P.size(),std::size_t((Center+250)*2*Ms)));
    if (Pilot==2)
    {
        Chirp(P,Center-565,.49,1240.,3680.);
        Chirp(P,Center-349,.49,1240.,3680.);
    }
    else
    {
        Place(P,Center-530,364,.49,[](int N)
        {
            return 3290.*Soft(N,16*Ms)*Soft(364*Ms-N,36*Ms)*std::sin(Tau*986.*N/Rate);
        });
    }
    return P;
}

inline std::vector<int16_t> Sound(Event Cue)
{
    switch (Cue)
    {
    case Event::Arrival:return Detail::Stop();
    case Event::Door:return Detail::Open();
    case Event::Stretcher:return Detail::Patient();
    case Event::Bag:return Detail::Cash();
    case Event::Relay:return Detail::Intercom();
    case Event::Good:case Event::Late:return Detail::Exchange(Cue==Event::Good);
    case Event::Clinic:case Event::Motel:return Detail::Finish(Cue==Event::Clinic);
    default:return {};
    }
}
}
