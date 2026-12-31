// №42 «Мам, это я». Двор, перекошенная калитка, чай и письмо.
// Стерео PCM16 LR 48 кГц. Реплики в субтитрах, музыки нет.
#pragma once
#include "PosadkaLetterTiming.h"
#include "PosadkaCafeFoley.h"

namespace PosadkaMothersYard::Foley
{
namespace Detail
{
using namespace PosadkaCafe::WindowSound;

// До ремонта громче улица за штакетником. Во время разговора
// крыльцо гасит шины, остаётся шелест листвы с обеих сторон.
inline Pcm Yard(int Span,Event E)
{
    Pcm Out(Span*Ms*2);
    const int Seed=104731*int(E);
    const bool Porch=E>=Event::Ask;
    for (int Side:{-1,1})
        Place(Out,9,Span-23,.88*Side,[=,Road=Air{},Leaves=Air{},Breeze=Air{}](int N) mutable
        {
            const double Airflow=Noise(Seed+N+31207*Side);
            const double Gust=std::min(1.,72.*std::abs(Breeze.Band(Airflow,.000016,.00022)));
            const double Street=Road.Band(Noise(Seed+N+73157*Side),.004,.051);
            const double Rustle=Leaves.Band(Airflow,.047,.36);
            return Soft(N,107*Ms)*Soft((Span-23)*Ms-N,173*Ms)*
                ((Porch ? 870.:1490.)*Street+(463.+971.*Gust)*Rustle);
        });
    return Out;
}

// На раму приходится первый удар, на защёлку — короткий отскок.
// Для мягкого закрытия амплитуда меньше, нет второго удара о стойку.
inline void Clunk(Pcm& Out,int At,double Pan,double Gain,bool Pin=false)
{
    static const Impulses Bank;
    Place(Out,At,198,Pan,[=](int N)
    {
        const double T=double(N)/Rate;
        const double Ring=std::sin(T*Tau*(Pin ? 751.:162.))+.49*std::sin(T*Tau*(Pin ? 1347.:412.));
        return Gain*(6630.*Ring*std::exp(-T/(Pin ? .033:.047))+
            7540.*Impulses::At(Pin ? Bank.Steel:Bank.Latch,N)+
            2790.*Impulses::At(Bank.Sheet,N-(Pin ? 893:1404)));
    });
}

inline void Creak(Pcm& Out,int At,int Span,double Pan,double Gain,bool Top)
{
    // Одна петля тянется под весом калитки, у второй короткий ход.
    // Когда штифт закусывает, меняются и давление, и тон трения.
    Place(Out,At,Span,Pan,[=,Grind=Air{},Turn=0.,Drag=0.](int N) mutable
    {
        const double Load=Soft(N,117*Ms)*Soft(Span*Ms-N,174*Ms);
        const double Grain=Grind.Band(Noise(N+113*At),.022,.33);
        Drag+=Tau*(7.4+11.*Load+4.5*Grain)/Rate;
        const double Pressure=Load*(.7+.30*std::sin(Drag));
        Turn+=Tau*((Top ? 639.:334.)+207.*Pressure+237.*Grain)/Rate;
        return Gain*Pressure*(2930.*std::sin(Turn)+1470.*std::sin(2.94*Turn)+3620.*Grain);
    });
}

inline void Repair(Pcm& Out,Event E)
{
    const bool Pin=E==Event::Pin;
    const int At=CueMs(E);
    const double Pan=Pin ? .42:-.26;
    Clunk(Out,89,Pan,.39);
    Creak(Out,At-1251,603,-.19,.76,false);
    Creak(Out,At-793,698,.43,1.,true);
    if (Pin) Clunk(Out,537,-.21,.57,true);
    // В момент сведения проушин на 32 мс гасим фон. Глухой щелчок
    // внизу и звонкий сверху размечены тем же CueMs, что и окно E.
    for (int N=(At-84)*Ms;N<(At+127)*Ms;++N)
    {
        const double Gain=Soft((At-32)*Ms-N,52*Ms)+Soft(N-At*Ms,127*Ms);
        for (int Ch:{0,1})
        {
            auto& S=Out[2*N+Ch];
            S=Add(0,Gain*S);
        }
    }
    Clunk(Out,At,Pan,1.32,Pin);
    Clunk(Out,At+283,-.67,.18,Pin);
}

inline void Letter(Pcm& Out,int At,int Span,double Pan,double Gain)
{
    // Длинная складка, затем бумага резко распрямляется.
    Place(Out,At,Span,Pan,[=,Page=Air{},Hand=Air{}](int N) mutable
    {
        const double Edge=Noise(N+At*107);
        const double Grip=std::abs(Hand.Band(Edge,.0004,.0041));
        const double Bend=1590.+59200.*Grip+2990.*Soft(6*Ms-std::abs(N-Span*36),6*Ms);
        return Gain*Bend*Page.Band(Edge,.14,.89)*Soft(N,71*Ms)*Soft(Span*Ms-N,117*Ms);
    });
}

inline void Cup(Pcm& Out,int At,double Side,double Gain)
{
    // Кружка касается стола, ложка дважды задевает край.
    Clunk(Out,At,Side,.43*Gain);
    for (int Delay:{34,122})
        Place(Out,At+Delay,231,Side,[=](int N)
        {
            const double T=double(N)/Rate;
            return Gain*(Delay==34 ? 1.:.46)*(2690.*std::sin(T*Tau*1093.)*std::exp(-T/.029)+
                3160.*std::sin(T*Tau*2621.)*std::exp(-T/.047)+1330.*std::sin(T*Tau*4466.)*std::exp(-T/.021));
        });
}

inline void Tea(Pcm& Out)
{
    Cup(Out,92,-.46,.93);
    Place(Out,436,1261,-.37,[Stream=Air{},Column=0.](int N) mutable
    {
        const double Flow=Soft(N,97*Ms)*Soft(1261*Ms-N,173*Ms);
        const double Splash=Stream.Band(Noise(N+785),.083,.51);
        Column+=Tau*(531.+.013*N+210.*Splash)/Rate;
        return Flow*(2890.*Splash+670.*std::sin(Column));
    });
    for (int At:{1742,1831}) Place(Out,At,59,-.37,[](int N)
    {
        return 3120.*std::sin(.155*N+.000082*N*N)*std::exp(-N/481.);
    });
    Cup(Out,2236,.29,.69);
}

inline void Step(Pcm& Out,int At,double Side,double Gain)
{
    Clunk(Out,At,Side,.51*Gain);
    Place(Out,At+93,272,Side,[=,Sole=Air{}](int N) mutable
    {
        return 4830.*Gain*Sole.Band(Noise(N+At),.018,.28)*Soft(N,28*Ms)*Soft(272*Ms-N,197*Ms);
    });
}

// За стеной гаража начинается работа компрессора из №43.
// Мотор выходит на режим за 0,43 с. После склейки уже крутится.
// Приглушённый выпуск слышен раз за оборот ремённого привода.
inline void Pump(Pcm& Out,bool Starting)
{
    const int Span=Starting ? 2511:3161;
    Place(Out,Starting ? 1452:13,Span,.73,[=,Motor=0.,Valve=Air{}](int N) mutable
    {
        const double Load=Starting ? Soft(N,430*Ms):1.;
        Motor+=Tau*(9.3+15.1*Load)/Rate;
        const double Exhaust=std::max(0.,std::sin(.47*Motor)-.68);
        const double Burst=Valve.Band(Noise(N+149),.009,.103);
        return Soft(N,Ms*(Starting ? 217:42))*Soft(Span*Ms-N,148*Ms)*
            (759.*std::sin(2.*Motor)+449.*std::sin(4.*Motor)+
             Exhaust*(13400.*Burst+1810.*std::sin(7.*Motor)));
    });
}
}

inline std::vector<int16_t> Sound(Event E)
{
    using namespace Detail;
    constexpr int Length[]={4000,2600,3200,2400,3200,3600,6000,6000,8000,4000,3200};
    static_assert(std::size(Length)==int(Event::Leave)+1);
    if (E<Event::Arrival || E>Event::Leave) return {};
    auto Out=Yard(Length[int(E)],E);
    switch (E)
    {
    case Event::Arrival:
        Knock(Out,330);
        Step(Out,1263,-.65,1.17);
        Step(Out,1874,-.31,1.22);
        Creak(Out,2213,872,.43,.74,false);
        Clunk(Out,3163,.49,.74);
        break;
    case Event::Lift:case Event::Pin:
        Repair(Out,E);
        break;
    case Event::Miss:
        Clunk(Out,53,.41,1.27);
        Clunk(Out,162,.38,.79,true);
        Creak(Out,227,742,-.21,.82,false);
        Clunk(Out,1114,-.17,.61);
        Step(Out,1659,-.36,.82);
        break;
    case Event::Open:
        Clunk(Out,136,-.29,.54,true);
        Clunk(Out,1350,.45,.39);
        Clunk(Out,1408,.44,.36,true);
        Step(Out,1843,-.13,.92);
        Step(Out,2487,-.49,.73);
        break;
    case Event::Ask:
        Tea(Out);
        break;
    case Event::Truth:
        Cup(Out,536,.29,.97);
        Clunk(Out,2921,.19,.52);
        Clunk(Out,3014,.18,.26);
        Cup(Out,4570,-.31,.61);
        break;
    case Event::Shift:
        Letter(Out,271,645,-.51,.63);
        Cup(Out,1822,-.41,.79);
        for (int I=0;I<3;++I) Letter(Out,2593+478*I,377,.22+.16*I,1.);
        Clunk(Out,4311,.53,.52);
        break;
    case Event::Read:
        Letter(Out,199,536,-.54,.84);
        Letter(Out,857,692,-.17,.96);
        Clunk(Out,1674,.19,.48);
        Letter(Out,2187,863,.45,.76);
        Letter(Out,5285,462,.42,.52);
        Cup(Out,6970,-.38,.73);
        break;
    case Event::Key:
        Clunk(Out,760,-.37,.94,true);
        Clunk(Out,811,-.29,.28);
        Clunk(Out,1381,.65,.53);
        Pump(Out,true);
        break;
    case Event::Leave:
        Pump(Out,false);
        Step(Out,265,-.37,.87);
        Step(Out,745,-.09,.77);
        Step(Out,1197,.21,.56);
        Step(Out,1753,.43,.45);
        Step(Out,2302,.56,.38);
        break;
    }
    return Out;
}
}
