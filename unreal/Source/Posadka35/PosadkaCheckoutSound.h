// №33. В «Старлете» снова слышны условные сигналы из звонка Данка.
// Все отметки привязаны к началу фрагмента. PCM16 LR, 48 кГц.
#pragma once
#include "PosadkaFamiliarSound.h"

#include "PosadkaCheckoutTiming.h"
namespace PosadkaCheckout::Foley
{
namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaWard::Corridor::Material;
using PosadkaWard::Corridor::Fabric;
using PosadkaWard::Corridor::Rubber;
using PosadkaWard::Corridor::Caster;
using PosadkaWard::Corridor::Outside;
using PosadkaStarlet::Foley::Detail::Click;
using PosadkaFamiliar::Foley::Detail::StrikeBody;

// Шорох шин у стекла переходит слева направо за светом фар.
inline Pcm Ambush()
{
    Pcm Out(2*2600*Ms);
    for (int I:{0,1})
        Place(Out,200+234*I,541,I ? .76:-.76,[I,Wheel=Air{}](int N) mutable
        {
            const double Rise=Soft(N,213*Ms)*Soft(541*Ms-N,303*Ms);
            return Rise*(6340.*Wheel.Band(Noise(N+10127*I),.008,.19)+
                         630.*std::sin(Tau*N*(119.-N*.0008)/Rate));
        });
    Outside(Out,850,1.06);
    // Первая трещина, осыпание осколков на стойку, медный ключ по дереву.
    Place(Out,1400,241,.65,[Crack=Air{}](int N) mutable
    {
        return 13800.*Crack.Band(Noise(N+398),.16,.94)*std::exp(-N/816.);
    });
    for (int I=0;I<36;++I)
    {
        const int At=1415+I*8+I*I/4+int(Noise(I)*6.);
        const double Hz=3050.+1900.*Noise(930+I);
        Place(Out,At,139,.25+.55*Noise(I+75),[I,Hz](int N)
        {
            const double Phase=Tau*Hz*N/Rate;
            return (2390.-49.*I)*std::exp(-N/1040.)*
                (std::sin(Phase)+.68*std::sin(2.39*Phase)+.46*Noise(N+I));
        });
    }
    StrikeBody(Out,1819,-.24,156.,.81,false);
    Keys(Out,Material(),2115,false);
    return Out;
}

// Упругие пластины движутся по направляющим. Скоба отзывается отдельно.
inline Pcm Blind()
{
    Pcm Out(2*1900*Ms);
    Fabric(Out,12,246,-.47,3910.);
    Click(Out,112,-.51,5140.,Material().Steel);
    Place(Out,135,1083,.28,[Roll=Air{},Shaft=0.](int N) mutable
    {
        const double V=Soft(N,314*Ms)*Soft(1083*Ms-N,242*Ms);
        Shaft+=Tau*(91.+213.*V)/Rate;
        return V*(4020.*Roll.Band(Noise(N+27),.012,.26)+811.*std::sin(Shaft));
    });
    int At=163;
    for (int I=0;I<23;++I)
    {
        Click(Out,At,I%2 ? .65:-.37,2840.+830.*Noise(91+I),Material().Sheet);
        At+=32+(I-11)*(I-11)/4;
    }
    const int Lock=CueMs(Event::Shutter);
    Click(Out,Lock,-.47,8630.,Material().Latch);
    StrikeBody(Out,Lock+7,-.34,152.,.94,true);
    Click(Out,Lock+81,.24,5240.,Material().Steel);
    Fabric(Out,Lock+145,360,-.47,2650.);
    return Out;
}

inline Pcm Jam()
{
    Pcm Out(2*1350*Ms);
    for (int At:{42,417,918})
    {
        const double Side=At==417 ? .38:-.42;
        StrikeBody(Out,At,Side,78.,1.32,true);
        Click(Out,At+14,-Side,6190.,Material().Sheet);
        Click(Out,At+67,Side,4460.,Material().Latch);
        StrikeBody(Out,At+41,-Side,167.,.39,true);
    }
    Rubber(Out,642,215,.55,.48);
    return Out;
}

inline Pcm Satchel()
{
    Pcm Out(2*1200*Ms);
    PosadkaStarlet::Foley::Detail::Slider(Out);
    StrikeBody(Out,838,.54,119.,.69,false);
    Click(Out,864,.51,4670.,Material().Latch);
    Fabric(Out,780,366,.51,5130.);
    return Out;
}

// Стук на выходе следует за опознавательным звуком. До него оставляем
// паузу даже в шумной прачечной. У двери видны и слышны два фиксатора.
inline Pcm Passage(Event Cue)
{
    Pcm Out(2*2500*Ms);
    using Prior=PosadkaFamiliar::Foley::Event;
    if (Cue==Event::Front)
    {
        Outside(Out,21,.58);
        Click(Out,871,-.34,4180.,Material().Steel);
    }
    else if (Cue==Event::Kitchen)
    {
        // Разгон и выбег сирены из №22 через динамик кухни.
        Place(Out,37,1110,-.45,[Horn=0.](int N) mutable
        {
            const double Hz=752.+421.*(1.-std::abs(2.*N/(1.14*Rate)-1.));
            Horn+=Tau*Hz/Rate;
            return Soft(N,35*Ms)*Soft(1110*Ms-N,198*Ms)*
                (2420.*std::sin(Horn)+550.*std::sin(2.*Horn));
        });
    }
    else if (Cue==Event::Ramp)
    {
        // Обе оси проходят стык, следом колёса упираются в порожек.
        Place(Out,31,1050,.42,[Tread=Air{}](int N) mutable
        {
            return 3670.*Tread.Band(Noise(N),.008,.16)*Soft(N,210*Ms)*Soft(1050*Ms-N,184*Ms);
        });
        for (int At:{151,387,652,888})
        {
            Caster(Out,At,-.51,.87);
            Caster(Out,At+22,.64,.67);
        }
        Rubber(Out,872,261,.46,.57);
    }
    else
    {
        const auto Signal=PosadkaFamiliar::Foley::Sound(Cue==Event::Bus ? Prior::Bus:
            Cue==Event::Laundry ? Prior::Laundry:Prior::Wheels);
        std::copy(Signal.begin(),Signal.end(),Out.begin()+2*Ms*124);
    }
    const int At=CueMs(Cue);
    StrikeBody(Out,At,-.18,259.,1.31,true);
    Click(Out,At,.47,9130.,Material().Steel);
    Click(Out,At+41,-.28,6420.,Material().Latch);
    Fabric(Out,At+177,426,.34,3700.);
    return Out;
}

// Два темпа на лестнице, у Царёва пауза перед последней ступенькой.
// Собственная фаза мотора для старта и торможения.
inline void Motor(Pcm& Out,int At,int Span,bool Brake)
{
    Place(Out,At,Span,-.42,[=,Manifold=0.,Tyres=Air{}](int N) mutable
    {
        const double V=Brake ? 1.-Soft(N,Span*Ms*4/5):Soft(N,Span*Ms*4/5);
        Manifold+=Tau*(28.+63.*V)/Rate;
        const double Pulse=std::sin(Manifold)+.83*std::sin(2.*Manifold)+.42*std::sin(4.*Manifold);
        return Soft(N,55*Ms)*Soft(Span*Ms-N,149*Ms)*
            ((541.+982.*V)*Pulse+V*5080.*Tyres.Band(Noise(N+15),.007,.153));
    });
}

inline Pcm Stairs()
{
    Pcm Out(2*2300*Ms);
    for (int At:{21,267,495,714,934,1162,1417,1751})
    {
        const bool Right=At==267 || At==714 || At==1162 || At==1751;
        const double Side=Right ? .55:-.61;
        StrikeBody(Out,At,Side,Right ? 123.:97.,.93,false);
        StrikeBody(Out,At+49,-Side,183.,.24,false);
        Fabric(Out,At+23,195,Side,3400.);
    }
    Motor(Out,1310,939,false);
    return Out;
}

inline Pcm Arrival()
{
    Pcm Out(2*1900*Ms);
    Motor(Out,14,897,true);
    Rubber(Out,233,404,.49,.91);
    for (int At:{585,879,1142})
    {
        const double Pitch=At==879 ? 448.:372.;
        Place(Out,At,299,At==879 ? -.74:.61,[=,Voice=0.,Throat=Air{}](int N) mutable
        {
            const double Rough=Throat.Band(Noise(N+At),.011,.19);
            Voice+=Tau*(Pitch+38.*std::sin(N*.00037)+125.*Rough)/Rate;
            const double Call=640.*std::sin(Voice)+830.*std::sin(2.*Voice)+711.*std::sin(3.*Voice);
            return Soft(N,31*Ms)*Soft(299*Ms-N,119*Ms)*(Call+1650.*Rough);
        });
    }
    Fabric(Out,1193,276,-.51,3410.);
    StrikeBody(Out,1503,-.71,83.,1.25,false);
    Click(Out,1513,-.69,6820.,Material().Latch);
    StrikeBody(Out,1543,.36,129.,.36,true);
    return Out;
}
}

inline std::vector<int16_t> Sound(Event Cue)
{
    switch (Cue)
    {
    case Event::Alarm: return Detail::Ambush();
    case Event::Shutter: return Detail::Blind();
    case Event::Impact: return Detail::Jam();
    case Event::Bag: return Detail::Satchel();
    case Event::Front:case Event::Bus:case Event::Laundry:
    case Event::Kitchen:case Event::Wheels:case Event::Ramp: return Detail::Passage(Cue);
    case Event::Clear: return Detail::Stairs();
    case Event::Home: return Detail::Arrival();
    default: return {};
    }
}
}
