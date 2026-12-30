// №39 «Бронза не звенит». Шумы лавки и механизм весов, PCM16 LR 48 кГц.
// У бронзы нет собственного звона. Звенят чашка весов, засов и дверь.
#pragma once
#include "PosadkaAppraisalRun.h"
#include "PosadkaMarketSound.h"

namespace PosadkaAppraisal::Foley
{
inline constexpr int CueMs(Event Cue,int I=0)
{
    if (Cue==Event::Weigh && (I==0 || I==1)) return 2000+117*I;
    if (I!=0) return -1;
    return Cue==Event::Lower ? 950:Cue==Event::Lift ? 480:-1;
}

namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaMarket::Foley::Detail::Rustle;
using PosadkaMarket::Foley::Detail::Tap;

inline void Interior(Pcm& Out,int At,int Span)
{
    // Вытяжка над прилавком и шорох улицы за стеклом.
    for (int S:{-1,1})
        Place(Out,At,Span,S*.73,[=,Glass=Air{}](int N) mutable
        {
            const double A=Tau*N/Rate;
            return Soft(N,53*Ms)*Soft(Span*Ms-N,134*Ms)*
                (254.*std::sin(A*(99.6+S*.14))+1880.*Glass.Band(Noise(N+S*51357),.008,.114));
        });
}

inline void Hinge(Pcm& Out,int At,double Side)
{
    Place(Out,At,364,Side,[Rub=Air{},Turn=0.](int N) mutable
    {
        const auto Speed=Soft(N,89*Ms)*Soft(364*Ms-N,249*Ms);
        const double Slip=Rub.Band(Noise(N+811),.014,.22);
        Turn+=Tau*(355.+397.*Speed+89.*Slip)/Rate;
        return Speed*(1980.*std::sin(Turn)+832.*std::sin(2.08*Turn)+2970.*Slip);
    });
}

inline Pcm Threshold(bool Leaving)
{
    const int End=Leaving ? 3000:3200;
    Pcm Out(2*Ms*End);
    // Дверь одна. Старый скрип и удар крылом по оси такие же,
    // как при входе. На выходе за звонком слышна связка ключей.
    Hinge(Out,37,.63);
    PosadkaMarket::Foley::Detail::Wing(Out,446);
    Interior(Out,721,End-759);
    if (Leaving)
    {
        Rustle(Out,768,457,-.73,.63);
        for (int At:{1029,1056,1160,1229,1708,1774,1858,1901})
            Tap(Out,At,At<1500 ? -.64:.18,.41,1850.+At%203,true);
        Tap(Out,2407,.59,.81,143.);
    }
    else
    {
        // Анкер и возвратное плечо часов тикают немного по-разному.
        for (int I=0;I<5;++I)
            Tap(Out,802+500*I,-.76,.29,I%2 ? 821.:633.);
        Rustle(Out,1369,848,.29,.39);
    }
    return Out;
}

inline Pcm Platform(Event Cue)
{
    const bool Lift=Cue==Event::Lift;
    const int At=CueMs(Cue);
    Pcm Out(2*Ms*1600);
    Rustle(Out,39,At-116,-.5,.43);
    // Рычага касается обмотанное основание птицы. При снятии та же
    // пружина сначала распрямляется, пустая чашка отскакивает от упора.
    Place(Out,At,525,-.11,[=,Felt=Air{},Coil=0.](int N) mutable
    {
        const double T=double(N)/Rate;
        const double Dust=Felt.Band(Noise(N+At),.009,.194);
        const double Weight=std::sin(Tau*(Lift ? 191.:92.)*T)+.45*std::sin(Tau*227.*T);
        Coil+=Tau*(Lift ? 329.+521.*Soft(N,232*Ms):486.-201.*Soft(N,168*Ms))/Rate;
        return ((Lift ? 5320.:9160.)*Weight+6870.*Dust)*std::exp(-T/.041)+
            1810.*std::sin(Coil)*Soft(N,47*Ms)*std::exp(-T/.159);
    });
    Tap(Out,At+131,.35,Lift ? .77:.35,Lift ? 560.:186.,Lift);
    Tap(Out,At+315,.42,.26,213.);
    if (Lift) Rustle(Out,933,569,.51,.59);
    return Out;
}

inline Pcm Dial()
{
    Pcm Out(2*Ms*3200);
    // Стрелка трижды проходит через отметку, каждый раз медленнее.
    for (int At:{13,771,1494})
    {
        const int Span=At==13 ? 597:At==771 ? 446:335;
        Place(Out,At,Span,.32,[=,Rack=Air{},Angle=0.](int N) mutable
        {
            const double Motion=Soft(N,Span*Ms/3)*Soft(Span*Ms-N,Span*Ms/2);
            Angle+=Tau*(6.+Motion*(At==13 ? 56.:At==771 ? 32.:17.))/Rate;
            const double Tooth=std::max(0.,std::sin(Angle)-.59);
            return Motion*(1440.+4780.*Tooth)*Rack.Band(Noise(N+At),.056,.38);
        });
    }
    // В паузе храповик находит зуб, короткий доводящий щелчок слышен
    // с другой стороны корпуса. Ноль отсчётов смещения в ближнем ухе.
    static const Impulses Stock;
    for (int I:{0,1})
        Place(Out,CueMs(Event::Weigh,I),85,I ? .39:-.32,[I](int N)
        {
            return (I ? .79:1.)*(7160.*Impulses::At(Stock.Latch,N)+
                3150.*Impulses::At(Stock.Steel,N-84)+2120.*Impulses::At(Stock.Sheet,N-341));
        });
    Interior(Out,2280,880);
    return Out;
}

inline Pcm Pencil()
{
    Pcm Out(2*Ms*2400);
    Rustle(Out,37,426,-.33,.93);
    Tap(Out,473,.37,.49,384.);
    // Обводка следа на бумаге, остановки карандаша на углах.
    for (int At:{580,792,1074,1247,1422,1768})
    {
        const int Span=At==792 || At==1422 ? 251:147;
        Place(Out,At,Span,(At-1000)/1700.,[=,Lead=Air{}](int N) mutable
        {
            const double Speed=Soft(N,29*Ms)*Soft(Span*Ms-N,63*Ms);
            return Speed*(4830.*Lead.Band(Noise(N+At*7),.19,.79)+471.*std::sin(.23*N));
        });
    }
    Tap(Out,2032,.49,.57,682.);
    return Out;
}

inline Pcm Grille()
{
    Pcm Out(2*Ms*3400);
    Interior(Out,11,3353);
    // Резко отодвинула табурет, стукнула ладонью по сетке, включила
    // свет за решёткой. Реплику хозяйки оставляем субтитрам.
    Hinge(Out,47,.71);
    Tap(Out,452,.57,.81,131.);
    for (int At:{766,1033,1121})
    {
        Tap(Out,At,.34,At==766 ? 1.12:.72,236.);
        Place(Out,At,419,.43,[At,Wire=Air{}](int N) mutable
        {
            const auto Mesh=Wire.Band(Noise(At+N),.049,.62);
            return std::exp(-N/4179.)*(3270.*Mesh+1670.*std::sin(.18*N)+1490.*std::sin(.184*N));
        });
    }
    Tap(Out,1792,.68,.81,591.,true);
    Tap(Out,1853,.76,.43,411.);
    Place(Out,1880,1483,.74,[Starter=Air{}](int N) mutable
    {
        const double A=Tau*99.7*N/Rate;
        return Soft(1483*Ms-N,156*Ms)*
            (774.*std::sin(A)+432.*std::sin(3.*A)+
             4970.*Starter.Band(Noise(N),.12,.78)*std::exp(-N/3921.));
    });
    return Out;
}

inline Pcm Drawer()
{
    Pcm Out(2*Ms*3000);
    Interior(Out,11,2932);
    Tap(Out,74,.7,.64,281.);
    Place(Out,92,638,.63,[Slide=Air{}](int N) mutable
    {
        const double Motion=Soft(N,144*Ms)*Soft(638*Ms-N,174*Ms);
        return Motion*(7840.*Slide.Band(Noise(N),.007,.123)+1180.*std::sin(.021*N));
    });
    Tap(Out,641,.57,.82,127.);
    for (int At:{892,1272,1591}) Rustle(Out,At,329,.38,.86);
    Rustle(Out,2026,690,-.39,1.14);
    return Out;
}

inline Pcm Handset(bool Connected)
{
    Pcm Out(2*Ms*(Connected ? 3400:3000));
    Interior(Out,14,Connected ? 3341:2948);
    if (Connected)
    {
        // Помехи на громкой связи и шорох микрофона между репликами.
        for (int At:{43,679,1467,2281,2658})
            Place(Out,At,593,-.31,[At,Phone=Air{},Mic=Air{}](int N) mutable
            {
                const double Pulse=Phone.Band(Noise(At*47+N),.049,.42);
                return Soft(N,6*Ms)*std::exp(-N/6739.)*
                    (6390.*Pulse+3730.*Mic.Band(Noise(N+At),.014,.18));
            });
        Tap(Out,314,0.,.46,499.);
    }
    else
    {
        Rustle(Out,26,406,-.58,.62);
        Tap(Out,482,-.23,.49,387.);
        // Один протяжный гудок контроля вызова из динамика телефона.
        Place(Out,816,1040,-.39,[Receiver=Air{}](int N) mutable
        {
            const double A=Tau*425.*N/Rate;
            return Soft(N,14*Ms)*Soft(1040*Ms-N,21*Ms)*
                (2370.*std::sin(A)+363.*std::sin(3.*A)+1160.*Receiver.Band(Noise(N),.084,.34));
        });
        Tap(Out,2607,-.31,.52,251.);
    }
    return Out;
}

inline Pcm Bolt()
{
    Pcm Out(2*Ms*2600);
    Interior(Out,21,2513);
    Hinge(Out,132,.63);
    Tap(Out,513,.71,1.37,92.);
    Tap(Out,589,.66,.58,174.);
    // Бороздки ключа в личинке, два оборота и уход засова в паз.
    for (int At:{1084,1121,1148,1187}) Tap(Out,At,.54,.23,1231.,true);
    for (int At:{1457,1941})
    {
        Tap(Out,At,.57,.62,273.);
        Tap(Out,At+186,.63,.78,203.,true);
    }
    return Out;
}
}

inline std::vector<int16_t> Sound(Event Cue)
{
    switch (Cue)
    {
    case Event::Shop:case Event::Door:return Detail::Threshold(Cue==Event::Door);
    case Event::Lower:case Event::Lift:return Detail::Platform(Cue);
    case Event::Weigh:return Detail::Dial();
    case Event::Miss:
    {
        using namespace Detail;
        Pcm Out(2*Ms*1800);
        // Нажали до упора. Лапка ударилась о край, стрелка вернулась.
        Tap(Out,27,.14,1.17,166.);
        for (int At:{144,327,463,548}) Tap(Out,At,.36,(709-At)/970.,479.,true);
        Rustle(Out,908,746,-.53,.54);
        return Out;
    }
    case Event::Stamp:return Detail::Pencil();
    case Event::Alarm:return Detail::Grille();
    case Event::Listen:return Detail::Drawer();
    case Event::Phone:case Event::Reply:return Detail::Handset(Cue==Event::Reply);
    case Event::Close:return Detail::Bolt();
    default:return {};
    }
}
}
