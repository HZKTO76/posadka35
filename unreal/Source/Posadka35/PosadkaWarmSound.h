// №37. Вокзал, кипятильник и чек. Стерео PCM16, 48 кГц.
// Хлопки Каспера синхронны с действием даже при отсутствии мастера.
#pragma once
#include "PosadkaWarmRun.h"
#include "PosadkaDebtSound.h"
#include "PosadkaShiftSound.h"
#include "PosadkaDeliverySound.h"
#include "PosadkaSpotSound.h"

namespace PosadkaWarm::Foley
{
inline constexpr int CueMs(Event Cue,int I)
{
    if (I<0 || I>1) return -1;
    return Cue==Event::Beat ? 1000+1500*I:Cue==Event::Cancel ? 800+800*I:-1;
}

namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaShift::Foley::Detail::Spoon;
using PosadkaShift::Foley::Detail::Thump;
using PosadkaShift::Foley::Detail::Receipt;

inline void Vent(Pcm& Out,int Duration)
{
    Place(Out,17,Duration-40,.45,[=,Fan=Air{}](int N) mutable
    {
        const auto Hum=Tau*49.83*N/Rate;
        return Soft(N,73*Ms)*Soft((Duration-40)*Ms-N,217*Ms)*
            (422.*std::sin(Hum)+306.*std::sin(2.04*Hum)+1840.*Fan.Band(Noise(308+N),.013,.14));
    });
}

inline Pcm Train()
{
    using namespace PosadkaDebt;
    Pcm Out(2*3200*Ms),Rail(2*WorkshopAudio::Frames);
    // Тот же гудок и отражение от пакгауза, которые Каспер слышал в №2.
    WorkshopAudio::Horn(Rail);
    for (int N=0;N<2060*Ms*2;++N) Out[N+645*Ms*2]=Add(0,.71*Rail[N+2700*Ms*2]);
    Vent(Out,3200);
    for (int I=0;I<4;++I)
    {
        const double Side=.71-.46*I;
        Thump(Out,143+725*I,Side,.62);
        Thump(Out,291+725*I,Side,.41);
    }
    return Out;
}

inline Pcm Pour()
{
    Pcm Out(2*3600*Ms);
    // Клапан закрылся, две капли, затем тишина для ответа Царёва.
    Vent(Out,1760);
    Spoon(Out,24,-.63,1.1);
    Place(Out,190,1290,-.38,[Jet=Air{},AirColumn=0.](int N) mutable
    {
        const double Fill=double(N)/(1290*Ms);
        const double Splash=Jet.Band(Noise(N+73),.09,.55);
        AirColumn+=Tau*(670.+725.*Fill+188.*Splash)/Rate;
        return Soft(N,43*Ms)*Soft(1290*Ms-N,163*Ms)*(3890.*Splash+670.*std::sin(AirColumn));
    });
    for (int At:{1496,1624}) Place(Out,At,76,-.52,[](int N)
    {
        return 3980.*std::sin(.126*N+.00009*N*N)*std::exp(-N/693.);
    });
    return Out;
}

inline Pcm Cancel()
{
    Pcm Out(2*1800*Ms);
    Vent(Out,717);
    Thump(Out,97,-.41,.71);
    // Последний звонок отмечает закрытие окна. Хвост остаётся
    // слышимым при подстраховке, когда таймер не прерывает дубль.
    for (int I:{0,1})
        Place(Out,CueMs(Event::Cancel,I),173,.52,[I](int N)
        {
            const double T=double(N)/Rate,A=Tau*T;
            return (I ? 1.06:1.)*(8830.*std::sin(1792.*A)*std::exp(-T/.061)+
                4940.*std::sin(3741.*A)*std::exp(-T/.034)+3820.*Noise(N)*std::exp(-T/.007));
        });
    return Out;
}

inline Pcm Beat(const PosadkaSound::Master* Song)
{
    constexpr int Count=2750*Ms;
    Pcm Out(2*Count);
    if (Song && Song->Ready())
    {
        Song->OnTheBet(Out.data(),Count,10.);
        for (int I=0;I<Count;++I)
        {
            double Gain=.85*Soft(I-8*Ms,64*Ms)*Soft(Count-15*Ms-I,106*Ms);
            for (int J:{0,1})
            {
                const int D=I-CueMs(Event::Beat,J)*Ms;
                Gain*=D<0 ? Soft(-D-46*Ms,74*Ms):Soft(D-21*Ms,92*Ms);
            }
            for (int C:{0,1}) Out[2*I+C]=Add(0,Gain*Out[2*I+C]);
        }
    }
    for (int J:{0,1})
        PosadkaSpot::Foley::Detail::Clap(Out,CueMs(Event::Beat,J),J ? .59:-.57,1.24);
    return Out;
}

// Наезд на стол. Пока связка лежит, слышны столешница и пластик.
// Поднявшись на кольце, ключ ударяет по брелоку и затихает в ладони.
inline void PickUpKeys(Pcm& Out,const Impulses& Bank)
{
    const auto Ring=[&](int At,double Pan,double Gain,int DecayMs)
    {
        Place(Out,At,85,Pan,[&](int N)
        {
            return Gain*Bank.Steel[N]*std::exp(-double(N)/(DecayMs*Ms));
        });
    };
    // Сначала касание костяшками, потом щелчок пластика под пальцем.
    Thump(Out,1860,.25,.36);
    Place(Out,1960,54,.28,[&](int N){return 3380.*Bank.Latch[N];});
    // Край ключа коротко скребёт стойку, затем выбирается люфт.
    Place(Out,2020,82,.32,[Scrape=Air{}](int N) mutable
    {
        return 3120.*Scrape.Band(Noise(N+2425),.12,.71)*Soft(N,3*Ms)*Soft(82*Ms-N,72*Ms);
    });
    Ring(2110,.36,8180.,38);
    Ring(2146,.40,5220.,24);
    Ring(2216,.44,2370.,15);
    Ring(2450,.50,4090.,12);
    Ring(2481,.52,1780.,8);
}

// Дополнительная съёмка у киоска. Крючки защёлок, стальное кольцо
// и деревянная стойка те же, что в прологе. Время от склейки в мс.
inline Pcm Shooting(Event Cue)
{
    const Impulses Bank;
    Pcm Out;
    const auto Click=[&](int At,double Pan,double Level)
    {
        Place(Out,At,85,Pan,[&](int N){return Level*Bank.Latch[N];});
    };
    const auto Rustle=[&](int At,int Length,double Pan,double Level)
    {
        // Отдельные складки поверх непрерывного трения упаковки.
        Place(Out,At,Length,Pan,[=,Paper=Air{},Wrinkle=0.](int N) mutable
        {
            const double Grain=Noise(At*59+N);
            Wrinkle+=.004*(Grain-Wrinkle);
            return Level*Soft(N,26*Ms)*Soft(Length*Ms-N,63*Ms)*
                (.24+14.*std::abs(Wrinkle))*Paper.Band(Grain,.16,.83);
        });
    };
    switch (Cue)
    {
    case Event::Greeting:
        Out.resize(2*3600*Ms);
        Click(25,-.33,7300.);
        Place(Out,86,93,-.33,[](int N)
        {
            return 3890.*std::sin(Tau*1480.*N/Rate)*Soft(N,4*Ms)*Soft(93*Ms-N,21*Ms);
        });
        Rustle(2365,840,.43,3450.);
        Thump(Out,2607,.35,.69);
        Thump(Out,3034,.57,.34);
        break;
    case Event::Unbox:
        Out.resize(2*5200*Ms);
        Rustle(26,990,-.41,4140.);
        // Корзина размыкает концевик. Вентилятор замедляется по
        // инерции, мотор включается только после защёлкивания.
        Place(Out,96,5070,.31,[Blade=0.,Fan=Air{}](int N) mutable
        {
            const double Spin=Soft(N,465*Ms)-Soft(N-1844*Ms,980*Ms)+Soft(N-4854*Ms,172*Ms);
            Blade+=Tau*Spin*154./Rate;
            return Spin*Soft(5070*Ms-N,96*Ms)*
                (536.*std::sin(Blade)+277.*std::sin(Blade*2.)+2760.*Fan.Band(Noise(N+608),.009,.18));
        });
        for (bool Closing:{false,true})
        {
            const int At=Closing ? 4310:1940,Length=Closing ? 640:690;
            Click(At,-.23,6520.);
            Place(Out,At,Length,-.24,[=,Track=Air{}](int N) mutable
            {
                const double Slide=std::sin(3.14159265*N/(Ms*Length));
                return (2550.+1600.*Slide)*Slide*Track.Band(Noise(At*11+N),.042,.44);
            });
            Thump(Out,At+Length,-.32,Closing ? 1.04:.77);
        }
        break;
    case Event::Vow:
        Out.resize(2*3200*Ms);
        Vent(Out,3200);
        Keys(Out,Bank,2440,false);
        break;
    case Event::Call:
        Out.resize(2*3200*Ms);
        for (int At:{0,540})
        {
            // Сначала дребезг телефона о стол, затем раскрутка вибромотора.
            Click(At,-.58,1670.);
            Place(Out,At,345,-.58,[At,PhaseRad=0.](int N) mutable
            {
                const double Spin=Soft(N,19*Ms)*Soft(345*Ms-N,73*Ms);
                PhaseRad+=Tau*159.*Spin/Rate;
                const double Rattle=std::max(0.,std::sin(PhaseRad)-.65);
                return Spin*(2900.*std::sin(PhaseRad)+1970.*std::sin(2.*PhaseRad)
                    +Rattle*(3120.*Noise(N+At)+4280.*std::sin(4.*PhaseRad)));
            });
        }
        Click(1062,-.54,4460.);
        PickUpKeys(Out,Bank);
        Rustle(2219,856,.52,3250.);
        break;
    case Event::Squint:
        Out.resize(2*2350*Ms);
        Click(13,-.31,6410.);
        Place(Out,1010,851,.18,[Breath=Air{}](int N) mutable
        {
            return 3820.*Breath.Band(Noise(N+721),.042,.251)*Soft(N,103*Ms)*Soft(851*Ms-N,584*Ms);
        });
        break;
    case Event::TakeOne:
        Out.resize(2*3800*Ms);
        Vent(Out,3800);
        for (int At:{96,518})
        {
            Click(At,-.45,8300.);
            Click(At+73,-.34,4790.);
        }
        Place(Out,3330,284,-.13,[Fly=Air{}](int N) mutable
        {
            return 5640.*Fly.Band(Noise(N+3721),.085,.82)*Soft(N,136*Ms)*Soft(284*Ms-N,204*Ms);
        });
        break;
    case Event::Erase:
        Out.resize(2*3800*Ms);
        Click(107,-.3,7130.);
        Rustle(158,430,-.28,4080.);
        Thump(Out,876,.16,1.13);
        Click(1640,.65,6090.);
        Place(Out,1675,2070,.71,[Steam=Air{}](int N) mutable
        {
            return Soft(N,1420*Ms)*Soft(2070*Ms-N,318*Ms)*
                (2680.*Steam.Band(Noise(N+7923),.041,.32)+317.*std::sin(Tau*99.5*N/Rate));
        });
        break;
    case Event::Watch:
        Out.resize(2*4600*Ms);
        // Припаркованная Читырка. Шорох улицы сквозь стекло и
        // один полный цикл щёток с паузой в нижней точке.
        Place(Out,12,4558,.31,[Cabin=Air{}](int N) mutable
        {
            return Soft(N,98*Ms)*Soft(4558*Ms-N,265*Ms)*
                (4360.*Cabin.Band(Noise(N+5011),.003,.052)+195.*std::sin(Tau*72.*N/Rate));
        });
        Click(807,.52,3860.);
        for (bool Back:{false,true})
        {
            const int At=Back ? 2130:882;
            Place(Out,At,1210,Back ? .47:-.42,[=,Glass=Air{},Motor=0.](int N) mutable
            {
                const double Sweep=std::sin(3.14159265*N/(1210*Ms));
                Motor+=Tau*(87.+45.*Sweep)/Rate;
                return Sweep*(2940.*Glass.Band(Noise(N+91*At),.013,.193)+461.*std::sin(Motor));
            });
            Thump(Out,At+1187,Back ? .52:-.52,Back ? .8:.47);
        }
        break;
    default:break;
    }
    return Out;
}
}

inline std::vector<int16_t> Sound(Event Cue,const PosadkaSound::Master* Song=nullptr)
{
    using namespace Detail;
    switch (Cue)
    {
    case Event::Train:return Train();
    case Event::Tea:return Pour();
    case Event::Cancel:return Cancel();
    case Event::Beat:return Beat(Song);
    case Event::Miss:
    {
        Pcm Out(2*940*Ms);
        Thump(Out,16,.73,.93);
        Spoon(Out,140,.31,.81,true);
        Vent(Out,940);
        return Out;
    }
    case Event::Paper:
    {
        auto Out=PosadkaDelivery::Foley::Detail::Thermal();
        Out.resize(2*3200*Ms);
        Vent(Out,3200);
        Thump(Out,2010,.65,.74);
        return Out;
    }
    case Event::Pen:
    {
        auto Out=Receipt(true);
        Out.resize(2*3200*Ms);
        Vent(Out,3200);
        Thump(Out,2751,.53,.71);
        return Out;
    }
    case Event::Reveal:
    {
        auto Out=Receipt(false);
        Out.resize(2*3000*Ms);
        Vent(Out,3000);
        Spoon(Out,1364,-.71,.79);
        Spoon(Out,1543,-.71,.43,true);
        return Out;
    }
    default:return Shooting(Cue);
    }
}
}
