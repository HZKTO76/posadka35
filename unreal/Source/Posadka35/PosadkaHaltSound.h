// №79. Путевая будка. Фон и близкие звуки рук, PCM16 LR 48 кГц.
#pragma once
#include "PosadkaHaltRun.h"
#include "PosadkaHaltSteps.h"
#include "PosadkaOpenAirSound.h"

namespace PosadkaHalt::Foley
{
inline constexpr int BeatMs=int(Seconds*1000.+.5),LoopMs=Take::WashSeconds*1000;
inline constexpr int LiftMs=int(LiftSeconds*1000.+.5),ListenMs=int(ListenSeconds*1000.+.5);
inline constexpr int GripMs=int(Take::FirstGap*1000.+.5),ReleaseMs=int(Take::LastGap*1000.+.5);
inline constexpr int FirstTapMs=1100,SecondTapMs=1470;
inline constexpr int PinchMs=1180,HandOffMs=1420,DropMs=2380,TicketMs=2700;
inline int SpanMs(const Take& V)
{
    if (V.Now==Phase::Lift) return LiftMs;
    if (V.Now==Phase::Listen) return int(V.Pause()*1000.+.5);
    return V.Waiting() ? LoopMs:V.Parts()*BeatMs;
}

namespace Detail
{
namespace Cafe=PosadkaCafe::WindowSound;
using Cafe::Air;
using Cafe::Pcm;
using Cafe::Ms;
using Cafe::Noise;
using Cafe::Soft;
using Cafe::Place;
using PosadkaOpenAir::Foley::Detail::MixPcm;
using PosadkaOpenAir::Foley::Detail::Tap;
using PosadkaOpenAir::Foley::Detail::Rustle;

// Щели в окне справа, тихий сквозняк у пола. Во время ожидания каждый
// оборот берёт новый участок шума. Низкие частоты считаем на 12 кГц.
inline Pcm Room(int Span,int Seed)
{
    Pcm Out(2*Ms*Span);
    for (int Ch:{0,1})
    {
        Air Wind,Draft,Gust;
        double Prev=0.;
        for (int N=4*Ms;N<(Span-4)*Ms;N+=4)
        {
            const double Airflow=Wind.Band(Noise(N+Seed),.004,.049);
            const double Window=Draft.Band(Noise(N-Seed+Ch*49317),.06,.46);
            const double Swell=Gust.Band(Noise(N+Seed+17273),.00002,.0003);
            const double Fade=Soft(N-4*Ms,33*Ms)*Soft((Span-4)*Ms-N,48*Ms);
            const double Next=Fade*(413.*Airflow+((Ch ? 157.:92.)+5230.*std::abs(Swell))*Window);
            for (int I=0;I<4;++I)
                Out[2*(N+I)+Ch]=MixPcm(0,Prev+(Next-Prev)*I/4.);
            Prev=Next;
        }
    }
    return Out;
}

// У входа слышен ближний состав. За последней репликой в другую сторону
// проходит дальний. Две тележки вагона бьют по одному стыку у будки.
inline Pcm Passing(bool Returning)
{
    constexpr int Span=5780;
    Pcm Out(2*Ms*Span);
    const int Seed=Returning ? 97631:5391;
    const double Gain=Returning ? .49:1.;
    const int Direction=Returning ? -1:1;
    for (int Ch:{0,1})
    {
        Air Wheel,Flange;
        double Prev=0.;
        for (int N=0;N<Span*Ms;N+=4)
        {
            const double Pan=(2.*N/(Span*Ms)-1.)*Direction;
            const double Level=Gain*Soft(N,1350*Ms)*Soft(Span*Ms-N,1900*Ms);
            const double Rumble=Wheel.Band(Noise(N+Seed),.007,.067);
            const double Steel=Flange.Band(Noise(Seed-N+Ch*6717),.061,.35);
            const double Next=Level*(.79+(Ch ? .48:-.48)*Pan)*(4940.*Rumble+977.*Steel);
            for (int I=0;I<4;++I)
            {
                auto& Sample=Out[2*(N+I)+Ch];
                Sample=MixPcm(Sample,Prev+(Next-Prev)*I/4.);
            }
            Prev=Next;
        }
    }
    const int Car=Returning ? 954:819;
    for (int Start=460;Start<Span-Car;Start+=Car)
        for (int Axle:{0,102,509,611})
        {
            const int T=Start+Axle*Car/819;
            const double Side=(1.6*T/Span-.8)*Direction;
            const double Level=Gain*Soft(T,1440)*Soft(Span-T,2020)*(.28+.05*Noise(T));
            Tap(Out,T,Side,Level,98.+9.*Noise(T+Seed));
            Tap(Out,T+16,Side,.24*Level,534.,true);
        }
    return Out;
}

inline void Train(Pcm& Out,int At,bool Returning)
{
    const auto Rail=Passing(Returning);
    const size_t First=size_t(At)*2*Ms;
    for (size_t I=0;I<Rail.size() && First+I<Out.size();++I)
        Out[First+I]=MixPcm(Out[First+I],Rail[I]);
}

// Слышно, как подошва ставится на доски, затем оседает передняя часть.
// У двери шаги тише. Первый шаг обратно приходится ещё на предыдущий план.
inline void Crossing(Pcm& Out,int Begin,int End)
{
    for (bool Back:{false,true})
    {
        const int Count=Back ? Exit::BackCount:Exit::OutCount;
        for (int I=1;I<=Count;++I)
        {
            const int When=Exit::Land(Back,I);
            if (When<Begin || When>=End) continue;
            // На крыльце вес переносится с пятки на носок. Внутри
            // шаг приближается к койке лишь после обратного порога.
            const bool Outside=Back && I>=3 && I<=8;
            const bool Pivot=Outside && (I==5 || I==6);
            const double Far=Back ? std::min(1.,double(Count-I)/(Count-9)):double(I)/Count;
            const double Load=(I==1 || I==Count ? .53:.92)+.08*Noise(When);
            const double Pan=-.34+.84*Far+(I%2 ? -.037:.037);
            const double Gain=Load*(1.-.58*Far)*(Pivot ? .64:Outside ? .84:1.);
            Place(Out,When-Begin,103,Pan,[=,Dust=Air{}](int N) mutable
            {
                const double Sole=Soft(N,2*Ms)*Soft(103*Ms-N,31*Ms);
                const double Board=std::sin(N*((Outside ? .0141:.0107)+.0012*Noise(When+3)))*std::exp(-N/1310.);
                const double Rub=Dust.Band(Noise(N+When*59),.046,.69);
                return Gain*Sole*(1140.*Board+2070.*Rub*(std::exp(-N/495.)+
                    (Pivot ? .92:.40)*std::exp(-std::abs(N-46*Ms)/(Pivot ? 1040.:370.))));
            });
        }
    }
}

// Трение в петле прерывистое. При замедлении падает высота скрипа,
// заедание пальца слышно и при обратном ходе, с другого края.
inline void Creak(Pcm& Out,int At,int Span,double Gain,double Hz,double Change)
{
    Place(Out,At,Span,.58,[=,Bearing=Air{},Drag=Air{},PhaseRad=0.](int N) mutable
    {
        const double White=Noise(At*71+N);
        const double Stick=Drag.Band(White,.00031,.0036);
        const double Speed=Hz+Change*N/(Span*Ms)+317.*Stick;
        PhaseRad+=Cafe::Tau*Speed/Cafe::Rate;
        const double Strain=std::sin(PhaseRad)+.37*std::sin(2.07*PhaseRad);
        const double Pressure=Soft(N,21*Ms)*Soft(Span*Ms-N,67*Ms)*(.3+std::abs(Stick)*12.);
        return Gain*Pressure*(412.*Strain+887.*Bearing.Band(White,.025,.21));
    });
}

// Первое касание ручки, утапливание язычка, возврат пружины.
// Два отдельных плана по обе стороны склейки на девятой секунде.
inline void Door(Pcm& Out,bool Listening)
{
    if (!Listening)
    {
        Tap(Out,Exit::GripMs,.58,.16,227.);
        Rustle(Out,Exit::GripMs,216,.58,.24);
        Tap(Out,8220,.57,.23,491.,true);
        Tap(Out,Exit::ReleaseMs,.57,.10,193.);
        Tap(Out,8566,.57,.09,358.,true);
        Creak(Out,8260,637,.74,317.,76.);
        return;
    }
    constexpr int Cut=3*BeatMs;
    Creak(Out,9020-Cut,200,.45,382.,-68.);
    Creak(Out,11624-Cut,351,.42,301.,54.);
    Creak(Out,12160-Cut,723,.68,401.,-116.);
    Tap(Out,12950-Cut,.54,.34,107.);
    Tap(Out,12973-Cut,.57,.15,527.,true);
}

// Слабое касание пальца. Кожа гасит удар за несколько миллисекунд.
// Второй раз Антон едва касается ладони, интервал тот же, что в №78.
inline void Touch(Pcm& Out,int At,double Gain)
{
    Place(Out,At,83,-.21,[=,Pad=Air{},Skin=Air{}](int N) mutable
    {
        const double White=Noise(At*37+N);
        const double Body=Pad.Band(White,.014,.13)*std::exp(-N/572.);
        const double Edge=Skin.Band(White,.12,.59)*std::exp(-N/161.);
        return Gain*(3260.*Body+1430.*Edge)*Soft(N,53);
    });
}

// Утюг справа берёт билет. Второй край скользит из пальцев
// Царёва слева. В полёте бумага затихает до касания обивки.
inline void Ticket(Pcm& Out)
{
    Rustle(Out,PinchMs,118,.14,.18);
    Rustle(Out,HandOffMs,171,-.17,.25);
    Rustle(Out,DropMs,144,.26,.30);
    Place(Out,DropMs,37,.26,[Edge=Air{}](int N) mutable
    {
        return 893.*Edge.Band(Noise(N+12359),.23,.87)*std::exp(-N/316.);
    });
    Rustle(Out,TicketMs,261,.22,.69);
    Rustle(Out,TicketMs+217,370,.05,.43);
    Place(Out,TicketMs+146,64,.18,[Fold=Air{}](int N) mutable
    {
        return 2490.*Fold.Band(Noise(N+953),.16,.95)*std::exp(-N/244.);
    });
}
}

inline std::vector<int16_t> Sound(const Take& V)
{
    const int Span=SpanMs(V);
    if (!Span) return {};
    auto Out=Detail::Room(Span,int(V.Now)*143729+(V.WashCycle()%4096)*8191);
    switch (V.Now)
    {
    case Phase::Entry:
        Detail::Train(Out,64,false);
        Detail::Tap(Out,123,.65,.33,162.);
        Detail::Rustle(Out,BeatMs+182,497,-.42,.43);
        break;
    case Phase::Lift:
        // Шорох куртки задаёт момент общего усилия. На выходе оседает койка.
        Detail::Rustle(Out,GripMs,ReleaseMs-GripMs,.16,.74);
        Detail::Tap(Out,ReleaseMs+58,-.16,.19,119.);
        Detail::Rustle(Out,ReleaseMs+74,517,-.19,.34);
        break;
    case Phase::Source:
        Detail::Rustle(Out,64,V.Caught ? 347:662,-.32,V.Caught ? .29:.62);
        if (V.Pick==1)
        {
            Detail::Tap(Out,BeatMs+918,.62,.26,148.);
            Detail::Crossing(Out,0,3*BeatMs);
            Detail::Door(Out,false);
        }
        break;
    case Phase::Listen:
        if (V.Pick==1)
        {
            Detail::Crossing(Out,3*BeatMs,3*BeatMs+Span);
            Detail::Door(Out,true);
        }
        if (V.Pick==3)
        {
            Detail::Touch(Out,FirstTapMs,1.);
            Detail::Touch(Out,SecondTapMs,.76);
        }
        break;
    case Phase::After:
        Detail::Ticket(Out);
        Detail::Train(Out,2*BeatMs,true);
        break;
    default:break;
    }
    return Out;
}
}
