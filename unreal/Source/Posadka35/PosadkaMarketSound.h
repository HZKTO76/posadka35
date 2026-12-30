// №38. Ряды на Базарной. Шумы и вариант с фрагментом r02, PCM16 LR 48 кГц.
#pragma once
#include "PosadkaMarketRun.h"
#include "PosadkaMaster.h"
#include "PosadkaCafeFoley.h"

namespace PosadkaMarket::Foley
{
namespace Detail
{
using namespace PosadkaCafe::WindowSound;

// Короткий контакт с корпусом предмета и первый отскок.
inline void Tap(Pcm& Out,int At,double Side,double Gain,double Hz,bool Metal=false)
{
    static const Impulses Stock;
    Place(Out,At,253,Side,[=](int N)
    {
        const double T=double(N)/Rate;
        const double Body=std::sin(Tau*Hz*T)+.44*std::sin(Tau*2.61*Hz*T);
        const auto& Contact=Metal ? Stock.Steel:Stock.Latch;
        return Gain*(6170.*Body*std::exp(-T/(Metal ? .065:.029))+
            5930.*Impulses::At(Contact,N)+2130.*Impulses::At(Stock.Sheet,N-557));
    });
}

// Независимые планы. Ровный гул фургонов у входа и приглушённый
// шум из соседнего ряда. Вблизи разборчивы шелест и удары ящиков.
inline void Arcade(Pcm& Out,int Duration,double Gain)
{
    const int Span=Duration-35;
    for (int Side:{-1,1})
        Place(Out,12,Span,.81*Side,[=,Road=Air{},Crowd=Air{}](int N) mutable
        {
            const double A=Tau*N/Rate;
            const double Murmur=1.+.34*std::sin(A*3.2+Side)+.28*std::sin(A*1.9);
            const double Street=3280.*Road.Band(Noise(N+Side*93571),.006,.059);
            const double Voices=1620.*Murmur*Crowd.Band(Noise(N+Side*2731),.045,.21);
            return Gain*Soft(N,95*Ms)*Soft(Span*Ms-N,213*Ms)*
                (Street+Voices+312.*std::sin(A*(95.+Side*9.)));
        });
}

inline void Rustle(Pcm& Out,int At,int Span,double Side,double Gain)
{
    Place(Out,At,Span,Side,[=,Paper=Air{},Fold=Air{}](int N) mutable
    {
        const auto Wave=Noise(N+At*29);
        const double Curl=std::abs(Fold.Band(Wave,.00025,.0026));
        return Gain*Soft(N,29*Ms)*Soft(Span*Ms-N,88*Ms)*
            (1290.+69800.*Curl)*Paper.Band(Wave,.17,.88);
    });
}

// Короткий фрагмент с микрофона Каспера. Жестяное крыло ударяет
// по оси и пружинит. На плёнке автобуса и при осмотре — один и тот же
// чистый дубль. Убираем фон за 43 мс до него и плавно возвращаем.
inline void Wing(Pcm& Out,int At)
{
    for (int I=-43*Ms;I<346*Ms;++I)
    {
        const double Bed=Soft(-I,43*Ms)+Soft(I-253*Ms,93*Ms);
        for (int Ch:{0,1})
        {
            auto& Sample=Out[2*(I+At*Ms)+Ch];
            Sample=Add(0,Sample*Bed);
        }
    }
    Tap(Out,At,-.06,.94,1647.,true);
    Place(Out,At+67,185,.11,[](int N)
    {
        const double A=Tau*N/Rate;
        return (3070.*std::sin(1647.*A)+1940.*std::sin(3551.*A))*std::exp(-N/2410.);
    });
}

inline Pcm Entrance(Event Cue)
{
    const int Span=Cue==Event::Market ? 3200:2700;
    Pcm Out(2*Ms*Span);
    Arcade(Out,Span,Cue==Event::Market ? 1.:.56);
    if (Cue==Event::Market)
    {
        Rustle(Out,229,800,-.77,.93);
        Tap(Out,672,.66,.77,109.);
        Tap(Out,788,.45,.39,146.);
        Rustle(Out,1473,1078,.51,.73);
        // Маленькие колёса тележки по стыкам бетонных плит.
        for (int I=0;I<5;++I)
        {
            const int At=1181+I*341+I*I*16;
            const double Pan=(66-31*I)/100.;
            Tap(Out,At,Pan,.31,186.);
            Tap(Out,At+123+I*4,Pan-.09,.22,207.);
        }
    }
    else if (Cue==Event::Thermos)
    {
        // Затёртая резьба, воздух под пробкой, крышка-стакан на прилавке.
        Tap(Out,117,-.53,.62,217.);
        for (int At:{256,741})
            Place(Out,At,385,-.38,[At,Scrub=Air{},Turn=0.](int N) mutable
            {
                const double Speed=Soft(N,112*Ms)*Soft(385*Ms-N,259*Ms);
                Turn+=Tau*(176.+(At==256 ? 613.:414.)*Speed)/Rate;
                return Speed*(1520.*std::sin(Turn)+2960.*Scrub.Band(Noise(N+At),.039,.39));
            });
        Place(Out,1157,393,-.33,[Jet=Air{}](int N) mutable
        {
            return 7810.*Jet.Band(Noise(N),.19,.82)*std::exp(-N/4420.);
        });
        Tap(Out,1162,-.33,.72,414.);
        Tap(Out,1894,-.13,.96,1235.,true);
        Tap(Out,1975,-.19,.39,1235.,true);
        Tap(Out,2022,-.23,.16,1235.,true);
    }
    else if (Cue==Event::Till)
    {
        // Выдвижной ящик кассы, колокольчик и мелочь в лотке.
        Tap(Out,57,.41,.56,312.);
        Tap(Out,218,.33,.85,236.);
        Tap(Out,242,.35,.67,1927.,true);
        Rustle(Out,296,370,.48,.63);
        Tap(Out,618,.55,.92,152.);
        for (int At:{642,664,748,764,811,937})
            Tap(Out,At,(36+At%31)/100.,.39,1660.+At%143,true);
        Rustle(Out,1274,568,-.25,1.14);
        Tap(Out,2134,.47,.91,164.);
    }
    else
    {
        // Гул тормозящего автобуса, сброс воздуха, створки на разных упорах.
        Place(Out,15,2450,-.65,[Disc=0.,Motor=0.,Pad=Air{}](int N) mutable
        {
            const double Speed=Soft(1130*Ms-N,1090*Ms);
            Disc+=Tau*(1267.+217.*Speed)/Rate;
            Motor+=Tau*(66.+52.*Speed)/Rate;
            const double Brake=Soft(N,570*Ms)*Soft(1080*Ms-N,186*Ms);
            return Soft(N,94*Ms)*Soft(2450*Ms-N,720*Ms)*
                (1720.*std::sin(Motor)+930.*std::sin(Motor*2.)+
                Brake*(1620.*std::sin(Disc)+2600.*Pad.Band(Noise(N),.021,.43)));
        });
        for (int At:{970,1427})
            Place(Out,At,725,At==970 ? -.58:.24,[At,Valve=Air{}](int N) mutable
            {
                return 6550.*Soft(N,27*Ms)*std::exp(-N/13200.)*Valve.Band(Noise(N+At),.11,.73);
            });
        Tap(Out,1492,.28,.76,147.);
        Tap(Out,2095,.18,.9,112.);
        Tap(Out,2212,.55,.77,134.);
        Wing(Out,1680);
    }
    return Out;
}

inline Pcm Sign(Event Cue)
{
    Pcm Out(2*1800*Ms);
    Arcade(Out,1800,.52);
    if (Cue==Event::Fish)
    {
        // Ряд жестяных чешуек задевает соседние пластины.
        for (int At:{162,207,328,341,479,1037,1132,1174})
            Tap(Out,At,-.71,.55,665.+At%331,true);
    }
    else if (Cue==Event::Bird)
    {
        // Флюгер с птицей. Порыв ветра поворачивает ось до стопора.
        for (int At:{97,736})
            Place(Out,At,503,-.04,[=,Axle=Air{},Wheel=0.](int N) mutable
            {
                const double Speed=Soft(N,198*Ms)*Soft(503*Ms-N,316*Ms);
                Wheel+=Tau*(At==97 ? 1357.:963.)*(.72+.28*Speed)/Rate;
                return Speed*(1130.*std::sin(Wheel)+3570.*Axle.Band(Noise(N+At),.05,.54));
            });
        Wing(Out,304);
        Tap(Out,1213,.09,.53,427.,true);
    }
    else
    {
        // Тяжёлая цепь в проушине и низкий удар якоря о доски.
        for (int At:{123,238,326,773,824,917})
            Tap(Out,At,.72,.46,322.+At%65,true);
        Tap(Out,381,.69,1.18,86.);
        Tap(Out,1124,.66,.72,86.);
    }
    return Out;
}

inline void Shutter(Pcm& Out,int At,double Gain)
{
    Place(Out,At,1110,.64,[=,Runner=Air{},Tooth=0.](int N) mutable
    {
        const double Travel=Soft(N,290*Ms)*Soft(1110*Ms-N,157*Ms);
        Tooth+=Tau*(8.1+14.9*Travel)/Rate;
        const double Friction=Runner.Band(Noise(N+At),.011,.33);
        const double Bump=std::max(0.,std::sin(Tooth));
        return Gain*Travel*(3810.*Friction+Bump*(1030.*std::sin(31.*Tooth)+4330.*Friction));
    });
    Tap(Out,At+1081,.58,1.21*Gain,131.);
    Tap(Out,At+1122,.71,.72*Gain,301.,true);
}

inline Pcm Call()
{
    Pcm Out(2*3500*Ms);
    // Неудавшийся первый вызов, треск линии и тихая пауза. Второй
    // вызов идёт в оба канала с начала окна действия без смещения.
    Place(Out,119,463,.18,[](int N)
    {
        const double A=Tau*99.7*N/Rate;
        return Soft(N,23*Ms)*Soft(463*Ms-N,146*Ms)*
            (1770.*std::sin(A)+1380.*std::sin(7.*A)+812.*std::sin(14.*A));
    });
    for (int At:{511,809,1367,1532})
        Place(Out,At,417,.39,[At,Radio=Air{}](int N) mutable
        {
            return 4170.*Soft(N,19*Ms)*std::exp(-N/7710.)*Radio.Band(Noise(N+At*83),.069,.69);
        });
    Place(Out,2100,1377,0.,[](int N)
    {
        const double A=Tau*100.*N/Rate;
        return Soft(1377*Ms-N,692*Ms)*(.72+.28*std::cos(A))*
            (7240.*std::sin(9.*A)+3280.*std::sin(18.*A)+1960.*std::sin(3.*A));
    });
    // Ближнее отражение от рифлёной ставни.
    Place(Out,2119,839,.61,[](int N)
    {
        return 1130.*std::sin(Tau*900.*N/Rate)*std::exp(-N/15800.);
    });
    return Out;
}

inline Pcm LineLoop()
{
    constexpr int Count=3400*Ms;
    Pcm Out(2*Count);
    // За 3,4 с проходит 170 периодов сети. Фильтры шипения запускаем
    // с конца той же дорожки, чтобы стык не прерывал открытый канал.
    for (int C:{0,1})
    {
        Air Wire;
        for (int I=-1024;I<Count;++I)
        {
            const double Static=Wire.Band(Noise((I<0 ? I+Count:I)+C*Count),.041,.29);
            if (I<0) continue;
            const double A=Tau*50.*I/Rate;
            Out[2*I+C]=Add(0,347.*std::sin(A)+517.*std::sin(2.*A)+1560.*Static);
        }
    }
    Shutter(Out,1069,.58);
    return Out;
}
}

namespace Detail
{
inline Pcm Ident(const PosadkaSound::Master* Song)
{
    // Царёв склеивает три дубля из осмотра. В паузе слышно чистое
    // крыло, которое Утюг сможет сопоставить с копией Халифакса.
    constexpr int Frames=2800*Ms;
    Pcm Out(2*Frames);
    if (Song && Song->Ready())
    {
        Song->OnTheBet(Out.data(),Frames,12.);
        for (int I=0;I<Frames;++I)
        {
            const double Gain=.77*Soft(I-12*Ms,85*Ms)*Soft(Frames-I-16*Ms,207*Ms);
            for (int C:{0,1}) Out[I*2+C]=Add(0,Gain*Out[I*2+C]);
        }
    }
    const auto Lift=[&](Event Cue,int From,int At,int Length)
    {
        const auto Source=Sign(Cue);
        for (int I=0;I<Length*Ms;++I)
        {
            const double Gain=.86*Soft(I,13*Ms)*Soft(Length*Ms-I,59*Ms);
            for (int C:{0,1})
            {
                auto& Sample=Out[(At*Ms+I)*2+C];
                Sample=Add(Sample,Gain*Source[(From*Ms+I)*2+C]);
            }
        }
    };
    Lift(Event::Anchor,304,67,583);
    Lift(Event::Fish,97,659,644);
    Lift(Event::Anchor,304,1330,562);
    Wing(Out,2051);
    return Out;
}
}

inline std::vector<int16_t> Sound(Event Cue,const PosadkaSound::Master* Song=nullptr)
{
    using namespace Detail;
    switch (Cue)
    {
    case Event::Market:case Event::Thermos:case Event::Till:case Event::Bus:return Entrance(Cue);
    case Event::Fish:case Event::Bird:case Event::Anchor:return Sign(Cue);
    case Event::Wrong:
    {
        Pcm Out(2*1800*Ms);
        Tap(Out,17,.35,.74,329.,true);
        Shutter(Out,175,1.);
        return Out;
    }
    case Event::Buzzer:return Call();
    case Event::Knock:
    {
        Pcm Out(2*1200*Ms);
        // Рукав в движении, кнопка под пальцем на .46 с, отпускание
        // в .64 с и ответный щелчок контактора внутри корпуса.
        Rustle(Out,28,349,-.23,.41);
        Tap(Out,460,.18,1.24,214.);
        Tap(Out,640,.18,.51,214.);
        Tap(Out,743,.58,.88,418.,true);
        return Out;
    }
    case Event::Line:return LineLoop();
    case Event::Ident:return Ident(Song);
    case Event::Promise:
    {
        Pcm Out(2*2800*Ms);
        Arcade(Out,2800,.6);
        Shutter(Out,148,.87);
        Rustle(Out,1628,684,-.41,.89);
        return Out;
    }
    case Event::Stamp:
    {
        Pcm Out(2*2800*Ms);
        Arcade(Out,2800,.48);
        Rustle(Out,134,514,-.41,1.);
        Tap(Out,758,.44,.51,189.);
        Tap(Out,1086,.12,1.68,162.);
        Tap(Out,1191,.23,.34,383.,true);
        Rustle(Out,1537,843,-.58,1.18);
        return Out;
    }
    default:return {};
    }
}
}
