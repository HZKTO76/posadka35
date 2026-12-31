// №47 «Проверка звука». Стерео PCM16 LR, 48 кГц.
// Только предметный звук, без музыки и голосов.
#pragma once
#include "PosadkaWardSound.h"
#include "PosadkaRowSound.h"

namespace PosadkaSoundcheck::Foley
{
enum class Event {Start,Signal,Swap,Breakdown,Rescue,Solo,Crew,Finish};
inline constexpr int FirstStopMs=100,SecondStopMs=500,HazardMs=1600,ActionMs=2100;

namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaWard::Corridor::Material;
using PosadkaWard::Corridor::Fabric;
using PosadkaEncore::Detail::Strike;

// Шум шин и ветер на открытой площадке. При остановке оставляем
// только дальнюю дорогу. Узкополосный фон интерполируем с 12 кГц.
inline Pcm Bed(int Span,Event E)
{
    Pcm Out(2*Span*Ms);
    Air Road,Airflow[2];
    const int Seed=471113*(1+int(E));
    int Previous[2]{};
    for (int I=8*Ms;I<=(Span-11)*Ms;I+=4)
    {
        const double Fade=Soft(I-8*Ms,65*Ms)*Soft((Span-11)*Ms-I,107*Ms);
        const double Roll=E==Event::Signal || E==Event::Breakdown ? Soft(1430*Ms-I,1240*Ms):0.;
        const double Tyres=(937.+2230.*Roll)*Road.Band(Noise(I+Seed),.01,.169);
        for (int Ch:{0,1})
        {
            const double Wind=Airflow[Ch].Band(Noise(2*I+Ch+Seed+41321),.037,.46);
            const int Next=int(Fade*(Tyres+647.*Wind));
            for (int J=0;J<4;++J)
                Out[2*(I+J)+Ch]=int16_t(Previous[Ch]+J*(Next-Previous[Ch])/4);
            Previous[Ch]=Next;
        }
    }
    return Out;
}

inline void Click(Pcm& Out,int At,double Side,double Level)
{
    Place(Out,At,86,Side,[=](int N)
    {
        return Level*(Impulses::At(Material().Latch,N)+.32*Impulses::At(Material().Sheet,N-224));
    });
}

// Шумоподавитель открывает полосу приёмника. Без экипажа связь
// несколько раз срывается. Сигналов в речевом канале нет.
inline void Radio(Pcm& Out,bool Weak)
{
    const int Span=Weak ? 1640:558;
    Place(Out,119,Span,.52,[=,Filter=Air{},Drop=Air{}](int N) mutable
    {
        const double Hiss=Filter.Band(Noise(N+12067),.056,.39);
        const double Burst=Drop.Band(Noise(N+63261),.00013,.0024);
        const double Gate=Weak ? 1.-.92*Soft(378*Ms-std::abs(N-684*Ms),104*Ms):
            .38+.62*Soft(326*Ms-N,214*Ms);
        return Soft(N,7*Ms)*Soft(Span*Ms-N,68*Ms)*Gate*(3850.+29600.*Burst)*Hiss;
    });
}

// Четыре цилиндра, по две вспышки на оборот. При отказе интервалы
// растут и часть вспышек пропадает. В конце нет искусственного рестарта.
inline void Diesel(Pcm& Out,bool Failing)
{
    if (!Failing)
    {
        Click(Out,758,-.29,4720.);
        Place(Out,804,492,-.46,[Bendix=Air{},Angle=0.](int N) mutable
        {
            Angle+=Tau*(126.+237.*Soft(N,262*Ms))/Rate;
            return Soft(492*Ms-N,88*Ms)*(720.*std::sin(Angle)+
                3460.*Bendix.Band(Noise(N+14381),.021,.197));
        });
    }
    static const auto Pulse=[]
    {
        std::array<float,81*Ms> Wave{};
        Strike(Wave,0,79.,.018,1320.);
        Strike(Wave,0,177.,.014,779.);
        Strike(Wave,0,1279.,.002,656.);
        Air Valve;
        for (int N=0;N<20*Ms;++N)
            Wave[N]+=float(Soft(20*Ms-N,20*Ms)*4360.*Valve.Band(Noise(N+713),.026,.37));
        return Wave;
    }();
    constexpr double Balance[]={1.,.83,.96,.88};
    const int At=Failing ? 27:1190,End=Failing ? 1320:3810;
    int Fire=0;
    for (double Time=At;Time<End;)
    {
        const int T=int(Time),Age=T-At;
        const double Rpm=Failing ? 1140.-793.*Soft(Age,End-At):
            823.+352.*Soft(Age,126)*Soft(772-Age,571);
        const double Load=Failing ? .34+.66*Soft(End-T,632):Soft(Age+42,137)*Soft(End-T,212);
        const double Strength=.78*Load*Balance[Fire++%4]*(1.+.07*Noise(T));
        if (!Failing || Age<627 || Noise(T+617)>.04)
            Place(Out,T,81,-.46,[=](int N){return Strength*Pulse[N];});
        Time+=30000./Rpm+.48*Noise(T+819);
    }
}

// Сигнал остановки из колонок фургона. Две одинаковые короткие
// посылки с ограничением усилителя и отражением от штабеля досок.
inline void Stop(Pcm& Out)
{
    for (int At:{FirstStopMs,SecondStopMs})
    {
        const auto Beep=[](int N)
        {
            const double X=std::sin(Tau*1033.*N/Rate);
            return Soft(N,3*Ms)*Soft(140*Ms-N,12*Ms)*std::clamp(3040.*X,-2210.,2210.);
        };
        Place(Out,At,140,.58,Beep);
        Place(Out,At+47,140,-.65,[&](int N){return .21*Beep(N);});
    }
}

inline void Exchange(Pcm& Out)
{
    Click(Out,188,-.71,6720.);
    Fabric(Out,304,658,-.52,2690.);
    // Связка переходит из рук в руки, на полпути цепляет замок ремня.
    for (int At:{1500,1541,1629,1756})
        Place(Out,At,86,.53-.004*(At-1500),[=](int N)
        {
            return (At==1500 ? 9840.:6820.)*Impulses::At(Material().Steel,N);
        });
    Click(Out,1633,.06,4590.);
    Fabric(Out,1921,750,-.47,3290.);
    // Хлопок двери Читырки из «На спор». Защёлка срабатывает
    // через 140 мс от начала движения воздуха у уплотнителя.
    const auto& Door=PosadkaRow::Venue::Car().Door;
    Place(Out,2960,350,-.72,[&](int N){return 1.47*Door[N];});
}

inline void Hazard(Pcm& Out)
{
    // Реле работает и после отказа двигателя. На замыкании отчётливый
    // удар якоря, на отпускании тише. 75 полных циклов в минуту.
    for (int I=0;I<6;++I) Click(Out,HazardMs+400*I,-.61,I%2 ? 4140.:6280.);
}

// Ящик со вторым микрофоном. На полу фургона звенят стальные уголки.
// При переносе на сиденье Читырки нижнюю часть удара гасит обивка.
inline void Case(Pcm& Out,bool Seat)
{
    const int At=Seat ? ActionMs:2670;
    const double Side=Seat ? -.43:.68;
    Fabric(Out,At-606,628,Side,Seat ? 3050.:2400.);
    Place(Out,At,237,Side,[=](int N)
    {
        const double T=double(N)/Rate;
        const double Box=std::exp(-T/.046)*(4910.*std::sin(Tau*128.*T)+1970.*std::sin(Tau*318.*T));
        return (Seat ? .76:1.)*Box+(Seat ? 2210.:4790.)*Impulses::At(Material().Sheet,N)+
            4860.*Impulses::At(Material().Steel,N-38*Ms)+2740.*Impulses::At(Material().Steel,N-93*Ms);
    });
    if (Seat)
    {
        Click(Out,349,.74,6840.);
        Fabric(Out,491,577,.57,2250.);
        // Сетка второго микрофона задевает мягкий карман чехла.
        Place(Out,1338,294,-.08,[Mesh=Air{}](int N) mutable
        {
            return Soft(N,48*Ms)*Soft(294*Ms-N,153*Ms)*
                (2140.*Mesh.Band(Noise(N+32551),.31,.94)+
                 3110.*Impulses::At(Material().Steel,N-63*Ms));
        });
        Fabric(Out,2570,603,-.46,2450.);
        Click(Out,3220,-.49,5360.);
    }
}

// Сначала карабин и кольцо проушины, затем ремень расправляется.
// При выборе слабины волокна скрипят, после натяжения отвечает рама.
inline void Tow(Pcm& Out)
{
    Fabric(Out,117,652,-.46,2580.);
    Place(Out,922,208,-.56,[](int N)
    {
        return 7130.*Impulses::At(Material().Sheet,N)+8160.*Impulses::At(Material().Steel,N-332)+
            6720.*Impulses::At(Material().Latch,N-64*Ms);
    });
    Fabric(Out,1246,687,.12,2230.);
    Place(Out,ActionMs,774,.44,[Fibres=Air{},Phase=0.](int N) mutable
    {
        const double Load=Soft(N,483*Ms)*Soft(774*Ms-N,312*Ms);
        const double Rub=Fibres.Band(Noise(N+29107),.042,.53);
        Phase+=Tau*(107.+327.*Load+151.*Rub)/Rate;
        return Load*(708.*std::sin(Phase)+2740.*Rub);
    });
    Place(Out,ActionMs+490,310,.56,[](int N)
    {
        return 3790.*Impulses::At(Material().Sheet,N)+
            4360.*std::sin(N*Tau*74./Rate)*std::exp(-N/3420.);
    });
}

// Вставляют штекер, проверяют сетку микрофона пальцем. В колонках
// хлопок мембраны звучит после прямого контакта, затем стихает зал.
inline void Stage(Pcm& Out)
{
    Click(Out,136,-.51,5470.);
    Fabric(Out,268,374,-.37,1850.);
    for (int At:{753,1198})
    {
        const double Gain=At==753 ? 1.:.67;
        Click(Out,At,-.37,5160.*Gain);
        const auto Pop=[=](int N)
        {
            return Gain*(3840.*std::sin(Tau*113.*N/Rate)*std::exp(-N/2160.)+
                2270.*Impulses::At(Material().Sheet,N));
        };
        Place(Out,At+13,226,.67,Pop);
        Place(Out,At+79,226,-.71,[&](int N){return .32*Pop(N);});
    }
}
}

inline std::vector<int16_t> Sound(Event E)
{
    if (E<Event::Start || E>Event::Finish) return {};
    auto Out=Detail::Bed(E==Event::Signal || E==Event::Finish ? 2000:4000,E);
    switch (E)
    {
    case Event::Start:
        Detail::Click(Out,84,.53,5370.);
        Detail::Radio(Out,false);
        Detail::Diesel(Out,false);
        Detail::Case(Out,false);
        break;
    case Event::Signal:Detail::Stop(Out);break;
    case Event::Swap:Detail::Exchange(Out);break;
    case Event::Breakdown:Detail::Diesel(Out,true);Detail::Hazard(Out);break;
    case Event::Rescue:Detail::Case(Out,true);break;
    case Event::Solo:Detail::Radio(Out,true);Detail::Click(Out,ActionMs,.29,7270.);break;
    case Event::Crew:Detail::Tow(Out);break;
    case Event::Finish:Detail::Stage(Out);break;
    }
    return Out;
}
}
