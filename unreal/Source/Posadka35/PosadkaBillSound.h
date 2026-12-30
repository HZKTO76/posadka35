// №27. Фельдшерский пункт. Стерео PCM16 48 кГц, только звуки сцены.
#pragma once
#include "PosadkaStarletSound.h"
#include "PosadkaBulletinSound.h"

namespace PosadkaBill::Foley
{
enum class Event { Entry, Shots, Brake, Bump, Gate, Door, Bag, Return };

namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaWard::Corridor::Material;
using PosadkaWard::Corridor::Fabric;
using PosadkaWard::Corridor::Caster;
using PosadkaWard::Corridor::Rubber;
using PosadkaWard::Corridor::Rail;
using PosadkaStarlet::Foley::Detail::Click;

inline Pcm Lobby()
{
    Pcm Out(2*2400*Ms);
    // Дроссель лампы над стойкой. Два сбоя старого пускателя.
    Place(Out,2,2396,.48,[Arc=Air{}](int N) mutable
    {
        const double Hum=Tau*99.84*N/Rate;
        const double Blink=Soft(63*Ms-std::abs(N-395*Ms),23*Ms)+Soft(39*Ms-std::abs(N-693*Ms),19*Ms);
        return Soft(N,37*Ms)*Soft(2396*Ms-N,185*Ms)*(1.-.86*Blink)*
            (728.*std::sin(Hum)+415.*std::sin(2.*Hum+.87)+213.*std::sin(5.*Hum)+
             1120.*Arc.Band(Noise(N+263),.017,.31));
    });
    for (int At:{345,695}) Click(Out,At,.63,2160.,Material().Latch);
    // Вилки поворачиваются по очереди, передние колёса пересекают швы.
    Rubber(Out,738,251,-.61,.82);
    Rubber(Out,886,158,.54,.48);
    for (int At:{1063,1617,1996})
    {
        Caster(Out,At,-.58,.49);
        Caster(Out,At+32,.57,.37);
    }
    return Out;
}

inline Pcm Window()
{
    Pcm Out(2*1950*Ms);
    // Двор за матовым стеклом. На третьем хлопке сдаёт штапик,
    // по раме проходит сухой треск, затихает дребезг шпингалета.
    PosadkaWard::Corridor::Outside(Out,28,.79);
    PosadkaWard::Corridor::Outside(Out,214,.46);
    PosadkaWard::Corridor::Outside(Out,655,.67);
    for (int At:{701,714,748,823,933,1098})
        Click(Out,At,-.67,4200.*(1300-At)/600.,Material().Sheet);
    Place(Out,702,364,-.74,[Crack=Air{}](int N) mutable
    {
        const double Wood=Crack.Band(Noise(N+626),.12,.93);
        return Wood*7490.*std::exp(-N/2510.)*(.78+.26*std::sin(.0034*N));
    });
    Click(Out,1133,-.69,2260.,Material().Steel);
    return Out;
}

inline Pcm Handle(bool Braked)
{
    Pcm Out(2*(Braked ? 1120:1480)*Ms);
    if (Braked)
    {
        Fabric(Out,11,511,-.72,3680.);
        Rail(Out,52,-.51,.68);
        Rubber(Out,119,326,.34,.83);
        Click(Out,364,.39,4610.,Material().Latch);
        Caster(Out,393,-.41,.54);
        Fabric(Out,515,469,-.57,2310.);
    }
    else
    {
        Caster(Out,21,.45,1.54);
        Caster(Out,53,-.41,1.17);
        Rail(Out,107,.37,1.04);
        // В соседнем помещении осыпается стекло. Сначала лопается лист,
        // за ним мелкие осколки с разной длительностью звона.
        Place(Out,368,593,-.71,[Glass=Air{}](int N) mutable
        {
            return 7980.*Glass.Band(Noise(N),.15,.76)*std::exp(-N/4610.);
        });
        for (int I=0;I<62;++I)
        {
            const double X=.5+.5*Noise(913+I);
            const int At=409+int(921.*X*X);
            const double Hz=3560.+2010.*Noise(I+650);
            Place(Out,At,133,-.55+.31*Noise(I+43),[=](int N)
            {
                const double Angle=Tau*Hz*N/Rate;
                return (1.-.73*X)*(1510.*std::sin(Angle)+641.*std::sin(Angle*1.74))*std::exp(-N/1130.);
            });
        }
    }
    return Out;
}

inline Pcm Through(bool Shutter)
{
    Pcm Out(2*Ms*(Shutter ? 1820:1270));
    if (Shutter)
    {
        // Слева (+X) движение засова и удар в ограничитель. Секции шторы заходят
        // на вал всё быстрее, у верхнего упора полотно слегка отскакивает.
        Click(Out,19,-.51,4190.,Material().Steel);
        Rail(Out,126,-.52,1.13);
        Place(Out,228,1251,-.39,[Motor=0.,Guide=Air{}](int N) mutable
        {
            Motor+=Tau*(63.+48.*Soft(N,840*Ms))/Rate;
            return Soft(N,106*Ms)*Soft(1251*Ms-N,135*Ms)*
                (1220.*std::sin(Motor)+730.*std::sin(2.9*Motor)+3290.*Guide.Band(Noise(N),.029,.35));
        });
        for (int At=283,I=0;At<1430;At+=std::max(47,85-2*I),++I)
            Click(Out,At,-.55,3750.+610.*Noise(At),Material().Sheet);
        Rail(Out,1472,-.32,.85);
        Click(Out,1612,-.31,3870.,Material().Steel);
    }
    else
    {
        // Правую дверь (−X) толкают плечом, язычок проскальзывает в коробке.
        Fabric(Out,8,274,.73,3110.);
        Rail(Out,91,.81,.92);
        Click(Out,161,.83,5730.,Material().Latch);
        Place(Out,197,845,.79,[Pin=Air{}](int N) mutable
        {
            const double T=double(N)/Rate;
            const double Drag=Pin.Band(Noise(838+N),.054,.59);
            return Soft(N,63*Ms)*Soft(845*Ms-N,266*Ms)*(1510.*std::sin(Tau*T*(676.-234.*T))+
                2660.*Drag+420.*std::sin(Tau*108.*T));
        });
        Click(Out,1064,.72,3110.,Material().Sheet);
    }
    return Out;
}

inline Pcm Search()
{
    Pcm Out(2*1760*Ms);
    PosadkaStarlet::Foley::Detail::Slider(Out);
    // Дно пустого саквояжа прогибается под рукой. Одна подкладка.
    Fabric(Out,779,557,-.23,5660.);
    Fabric(Out,1124,567,.31,4820.);
    for (int At:{955,1363}) Place(Out,At,236,At==955 ? -.39:.38,[](int N)
    {
        return (2890.*std::sin(Tau*137.*N/Rate)+1380.*std::sin(Tau*224.*N/Rate))*std::exp(-N/1800.);
    });
    return Out;
}

inline Pcm Distant()
{
    // Та же пара гудков, что у турцентра в №25. Снаружи, за двумя дверями.
    Pcm Source(2*1350*Ms),Out(Source.size());
    for (int Side:{0,1})
    {
        PosadkaBulletin::Foley::Detail::Horn(Source,241,Side,false);
        PosadkaBulletin::Foley::Detail::Horn(Source,531,Side,true);
    }
    for (int Delay:{0,87,155})
    {
        const double Gain=Delay==0 ? .29:Delay==87 ? .091:.044;
        Place(Out,Delay,1040,Delay==87 ? -.42:.55,[&,Gain,Glass=0.](int N) mutable
        {
            Glass+=.073*(.5*(Source[2*N]+Source[2*N+1])-Glass);
            return Gain*Glass;
        });
    }
    return Out;
}
}

inline std::vector<int16_t> Sound(Event Cue)
{
    switch (Cue)
    {
    case Event::Entry:return Detail::Lobby();
    case Event::Shots:return Detail::Window();
    case Event::Brake:case Event::Bump:return Detail::Handle(Cue==Event::Brake);
    case Event::Gate:case Event::Door:return Detail::Through(Cue==Event::Gate);
    case Event::Bag:return Detail::Search();
    case Event::Return:return Detail::Distant();
    default:return {};
    }
}
}
