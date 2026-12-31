// №45 «Сдача мелочью». Стерео PCM16 LR, 48 кГц. Реплики в субтитрах.
// Диктофон воспроизводит контакты из этой сцены, музыки здесь нет.
#pragma once
#include "PosadkaSpareTiming.h"
#include "PosadkaLatchSound.h"

namespace PosadkaSpare::Foley
{
namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaEncore::Detail::Strike;
using PosadkaMothersYard::Foley::Detail::Clunk;
using PosadkaMothersYard::Foley::Detail::Step;
using PosadkaMothersYard::Foley::Detail::Creak;
using PosadkaMothersYard::Foley::Detail::Letter;
using PosadkaWard::Corridor::Fabric;
using PosadkaWard::Corridor::Material;

// Один ключ даёт сухой удар бородкой, затем ушком. На кольце ещё два
// соседних ключа с разным ходом и дребезг разрезной пружины.
inline void Key(Pcm& Out,int At,double Side,double Gain,bool Ring=false)
{
    Place(Out,At,Ring ? 257:129,Side,[=](int N)
    {
        const auto Tooth=[&](int Age)
        {
            return 13290.*Impulses::At(Material().Steel,Age)+
                5860.*Impulses::At(Material().Latch,Age-8*Ms);
        };
        double X=Tooth(N);
        if (Ring)
            X+=.85*Tooth(N-37*Ms)+.68*Tooth(N-89*Ms)+
                4920.*Impulses::At(Material().Steel,N-143*Ms);
        return Gain*X;
    });
}

// Царапины на столе возбуждают металл в разных местах по ходу ключа.
// Движение между двумя краями стола слышно и при закрытых глазах.
inline void Slide(Pcm& Out,bool Ring)
{
    const int Begin=Ring ? 500:800,End=CueMs(Ring ? Event::Return:Event::Friend);
    const double From=Ring ? -.51:.42,To=Ring ? .63:-.56;
    Key(Out,Begin,From,.59,Ring);
    for (bool FarEnd:{false,true})
        Place(Out,Begin,End-Begin,FarEnd ? To:From,[=,Dust=Air{},Grain=Air{}](int N) mutable
        {
            const double T=double(N)/((End-Begin)*Ms),Position=T*T*(3.-2.*T);
            const double Ridge=Grain.Band(Noise(N+18765),.001,.012);
            const double Scrape=Dust.Band(Noise(N+1582),.073,.56);
            return 4.*T*(1.-T)*(FarEnd ? Position:1.-Position)*
                ((2980.+13330.*Ridge)*Scrape+3760.*Ridge);
        });
    if (Ring) Key(Out,Begin+468,.01,.42,true);
    Key(Out,End,To,1.03,Ring);
    Fabric(Out,End+181,424,To,1890.);
}

inline void Gate(Pcm& Out,bool Quiet)
{
    if (Quiet)
    {
        // После драки Вайпер всё ещё у ворот. Створка не открывается.
        Fabric(Out,1776,324,.36,2640.);
        Clunk(Out,2050,.52,1.08);
        Place(Out,2050,511,.49,[](int N)
        {
            const double T=double(N)/Rate;
            return 4470.*std::exp(-T/.103)*(std::sin(Tau*91.*T)+.48*std::sin(Tau*207.*T));
        });
        Step(Out,2855,.39,.67);
    }
    else
    {
        Clunk(Out,2050,.52,.74,true);
        Creak(Out,2110,1047,.58,.66,false);
        Clunk(Out,3142,.76,.62);
    }
}

// Моды пятака и короткий отклик столешницы. Тот же пятак слышен при
// осмотре, падении, неудаче записи и в динамике телефона.
inline void Edge(Pcm& Out,int At,double Side,double Gain,int Span=142)
{
    static const auto Hit=[]
    {
        std::array<float,142*Ms> Wave{};
        Strike(Wave,0,4277.,.039,5170.);
        Strike(Wave,0,4391.,.032,3350.);
        Strike(Wave,0,7827.,.014,2930.);
        Strike(Wave,0,10930.,.008,1580.);
        Strike(Wave,0,352.,.015,3380.);
        for (int N=0;N<Impulses::Size;++N) Wave[N]+=4530.f*Material().Sheet[N];
        return Wave;
    }();
    Place(Out,At,std::min(Span,142),Side,[=](int N){return Gain*Hit[N];});
}

// По мере уменьшения наклона диска к столу интервалы между касаниями
// обода сокращаются. Амплитуда убывает, в конце пятак ложится плашмя.
inline void Take(Pcm& Out)
{
    constexpr int At=CueMs(Event::Roll);
    Edge(Out,At,-.27,1.12);
    Edge(Out,At+24,.61,.21);  // отражение от стены
    Edge(Out,At+87,-.08,.63);
    int Contact=At+205;
    for (int I=0;Contact<SpinEndMs-41;++I)
    {
        const int Left=SpinEndMs-Contact;
        const double T=Left/double(SpinEndMs-At-205);
        const double Side=.25-.32*T+(I%2 ? .12:-.12)*T;
        Edge(Out,Contact,Side,(.13+.39*T)*(.94+.11*Noise(I+731)),std::min(78,Left));
        Contact+=9+int(126.*T*T);
    }
    Place(Out,At+162,SpinEndMs-At-162,.08,[Grain=Air{}](int N) mutable
    {
        const double Load=Soft(N,147*Ms)*Soft((SpinEndMs-At-162)*Ms-N,420*Ms);
        return Load*1140.*Grain.Band(Noise(N+7161),.033,.49);
    });
    Place(Out,SpinEndMs-56,56,.23,[](int N){return 6170.*Impulses::At(Material().Sheet,N);});

    // Узнаваемый сигнал по металлу из №44, включая короткое отражение.
    constexpr int Start=PosadkaLatch::Foley::CueMs(PosadkaLatch::Foley::Event::Knock);
    Pcm Tap(2*Ms*300);
    PosadkaLatch::Foley::Detail::Signal(Tap);
    for (int Beat:{FirstTapMs,SecondTapMs})
    {
        const int Offset=2*(Beat-Start)*Ms;
        const double Gain=Beat==FirstTapMs ? .94:.79;
        for (int I=0;I<int(Tap.size());++I) Out[Offset+I]=Add(Out[Offset+I],Gain*Tap[I]);
    }
}

inline void Replay(Pcm& Out)
{
    Pcm Tape(Out.size());
    Take(Tape);
    // Узкая полоса телефонного динамика и складывание каналов микрофона.
    // Сам двор остаётся в стерео, слышен и между ударами.
    Place(Out,700,3200,-.31,[&Tape,Speaker=Air{}](int N) mutable
    {
        const int P=2*(700*Ms+N);
        const double X=Speaker.Band(.5*(Tape[P]+Tape[P+1]),.042,.61);
        return 1.98*X/(1.+std::abs(X)/12900.);
    });
    Fabric(Out,56,387,-.36,1610.);
}

inline void Overload(Pcm& Out)
{
    constexpr int At=CueMs(Event::Miss);
    Pcm Mic(700*Ms*2);
    Edge(Mic,At,.08,1.2);
    // Перегружен вход диктофона. На выходе оставляем запас по уровню.
    Place(Out,At,192,.16,[&](int N)
    {
        const double X=Mic[2*(At*Ms+N)+1];
        return 8430.*X/(832.+std::abs(X));
    });
    Edge(Out,At+208,.37,.65);
    Edge(Out,At+347,.56,.41);
    Edge(Out,At+417,.69,.23);
    Fabric(Out,952,373,.62,2580.);
}

inline void Sign(Pcm& Out)
{
    Letter(Out,63,311,.31,.64);
    for (int At:{400,577,812,941,1228,1526})
    {
        const int Span=At==1526 ? 324:124+At%41;
        Place(Out,At,Span,.38-.00021*At,[=,Pen=Air{},Hand=Air{}](int N) mutable
        {
            const double Stroke=Soft(N,31*Ms)*Soft(Span*Ms-N,72*Ms);
            const double Grain=Pen.Band(Noise(N+At*19),.17,.78);
            const double Grip=Hand.Band(Noise(N+At*71),.001,.014);
            return Stroke*Grain*(2470.+13740.*Grip);
        });
    }
    Letter(Out,2218,429,-.21,.59);
    Key(Out,CueMs(Event::Crew),-.21,.83);
    Letter(Out,3431,512,-.28,.73);
}

// Четыре цилиндра, два импульса за оборот коленвала. При выключении
// зажигания прекращаются вспышки, маховик ещё несколько раз проворачивается.
inline void Car(Pcm& Out,bool Start)
{
    const int At=CueMs(Start ? Event::Exit:Event::Arrival);
    if (Start)
    {
        Clunk(Out,350,-.32,.46,true);
        Place(Out,350,562,-.41,[Bendix=Air{},Angle=0.](int N) mutable
        {
            const double Rpm=Soft(N,267*Ms);
            Angle+=Tau*(173.+208.*Rpm)/Rate;
            return Soft(562*Ms-N,82*Ms)*(1360.*std::sin(Angle)+
                4190.*Bendix.Band(Noise(N+1568),.026,.26));
        });
    }
    const int Begin=Start ? At:15,Span=Start ? 3120:1220;
    // У выхлопа узкая полоса. Считаем его на 12 кГц с интерполяцией,
    // оставляя щелчок реле и визг стартера на полных 48 кГц.
    Place(Out,Begin,Span,-.48,[=,Angle=0.,Valve=Air{},Last=0.,Next=0.](int N) mutable
    {
        if (!(N%4))
        {
            const double Run=Start ? Soft(N,139*Ms):Soft((At-Begin)*Ms-N,39*Ms);
            const double Spin=Start ? Run:Soft(Span*Ms-N,428*Ms);
            const double Rev=Start ? Soft(781*Ms-N,541*Ms):0.;
            Angle+=4.*Tau*(4.+Spin*(10.6+10.4*Rev)+.19*Noise(N+491))/Rate;
            const double Pulse=std::sin(Angle*2.);
            const double Gas=Valve.Band(Noise(1729+N),.028,.42)*std::max(0.,Pulse+.09);
            Last=Next;
            Next=Soft(N,43*Ms)*Soft(Span*Ms-N,241*Ms)*
                (542.*Spin*std::sin(Angle*4.)+Run*(1380.*Pulse+4300.*Gas+567.*std::sin(6.*Angle)));
        }
        return Last+(Next-Last)*.25*(N%4);
    });
    if (!Start) Clunk(Out,At,-.41,.48,true);
}
}

inline std::vector<int16_t> Sound(Event E,bool Quiet=false)
{
    using namespace Detail;
    constexpr int Length[]={6000,2000,2000,2000,4000,4000,2000,4000,6000,6000,6000,4000};
    static_assert(std::size(Length)==int(Event::Exit)+1);
    if (E<Event::Arrival || E>Event::Exit) return {};
    // Тот же двор, что в №44. У обоих вариантов ворот одинаковый фон.
    namespace Yard=PosadkaLatch::Foley;
    auto Out=Yard::Detail::Outside(Length[int(E)],Yard::Event(int(E)%(int(Yard::Event::Exit)+1)));
    switch (E)
    {
    case Event::Arrival:
        Car(Out,false);
        Key(Out,1500,-.36,.85,true);
        Step(Out,1840,-.27,.76);
        Step(Out,2408,.08,1.);
        Clunk(Out,3100,.52,.71,true);
        Creak(Out,3144,727,.58,.57,true);
        Step(Out,4120,.38,.66);
        Clunk(Out,4935,.56,.56);
        break;
    case Event::Ring:case Event::Spare:case Event::Coin:
    {
        const double Side=E==Event::Ring ? -.46:E==Event::Coin ? .38:.08;
        Fabric(Out,58,337,Side,1580.);
        if (E==Event::Coin) Edge(Out,CueMs(E),Side,.92);
        else Key(Out,CueMs(E),Side,1.09,E==Event::Ring);
        Fabric(Out,1150,354,Side,1960.);
        break;
    }
    case Event::Return:Slide(Out,true); Gate(Out,Quiet); break;
    case Event::Roll:Fabric(Out,244,584,-.24,1990.); Take(Out); break;
    case Event::Miss:Overload(Out); break;
    case Event::Listen:Replay(Out); break;
    case Event::Friend:
        Slide(Out,false);
        Fabric(Out,2650,487,-.49,2290.);
        Step(Out,4078,-.37,.83);
        Step(Out,4679,-.51,.61);
        break;
    case Event::Glove:
        Clunk(Out,550,.61,.68,true);
        Clunk(Out,818,.58,.41);
        Key(Out,CueMs(E),.58,.91);
        Clunk(Out,CueMs(E)+43,.55,.45);
        Fabric(Out,2880,495,.46,2120.);
        Clunk(Out,3400,.58,.88);
        Clunk(Out,3426,.6,.39,true);
        break;
    case Event::Crew:Sign(Out); break;
    case Event::Exit:Car(Out,true); break;
    }
    return Out;
}
}
