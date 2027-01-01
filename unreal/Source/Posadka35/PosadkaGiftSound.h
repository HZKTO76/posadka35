// №82. Ветер у обочины, термос и улика за закрытой дверью.
// Стерео PCM16 LR, 48 кГц. Технические шумы не зависят от наличия речи.
#pragma once
#include "PosadkaGiftRun.h"
#include "PosadkaCinemaSound.h"
#include "PosadkaLotSound.h"

namespace PosadkaGift::Foley
{
inline constexpr int BeatMs=int(Seconds*1000.+.5),ListenMs=int(ListenSeconds*1000.+.5);
inline constexpr int FirstKeyMs=1400,SecondKeyMs=3800,PeriodMs=SecondKeyMs-FirstKeyMs;
inline constexpr int ClipMs=2000,LeadMs=1100,StartMs=FirstKeyMs-LeadMs,ClickMs=145;
static_assert(BeatMs==3000 && ListenMs==5400 && StartMs+PeriodMs+ClipMs<=ListenMs);
inline int SpanMs(const Take& V)
{
    if (V.Now==Phase::Listen) return ListenMs;
    return V.Waiting() ? Take::WashSeconds*1000:V.Parts()*BeatMs;
}

namespace Detail
{
namespace Cafe=PosadkaCafe::WindowSound;
using Cafe::Air;
using Cafe::Pcm;
using Cafe::Ms;
using Cafe::Rate;
using Cafe::Noise;
using Cafe::Soft;
using Cafe::Tau;
using Cafe::Place;
using PosadkaOpenAir::Foley::Detail::MixPcm;
using PosadkaOpenAir::Foley::Detail::Tap;
using PosadkaOpenAir::Foley::Detail::Rustle;

// Слева тянет с дороги. Справа над дверью вздрагивает кожух вытяжки.
// На ожидании меняем порыв ветра, но оставляем положение источников.
inline Pcm Outside(int Span,int Seed)
{
    Pcm Out(96*Span);
    for (int Ch:{0,1})
    {
        Air Wind,Gust,Hood;
        double Prev=0.;
        for (int N=6*Ms;N<(Span-6)*Ms;N+=4)
        {
            const double Breeze=Wind.Band(Noise(38331*Ch+N-Seed),.002,.096);
            const double Strength=Gust.Band(Noise(N+Seed+8102),.00012,.0014);
            const double Exhaust=Hood.Band(Noise(N+Seed+7323*Ch),.011,.21);
            const double Front=(997.+14230.*std::abs(Strength))*Breeze;
            const double Gate=Soft(N-6*Ms,93*Ms)*Soft((Span-6)*Ms-N,116*Ms);
            const double Next=Gate*(Ch ? .53*Front+614.*Exhaust:Front+318.*Exhaust);
            for (int J=0;J<4;++J) Out[2*(N+J)+Ch]=MixPcm(0,Prev+.25*J*(Next-Prev));
            Prev=Next;
        }
    }
    return Out;
}

// След от поворота чашки на сухой резьбе и короткий звон ободка.
inline void Flask(Pcm& Out,int At,double Pan,double Gain)
{
    Place(Out,At,272,Pan,[=,Turn=0.,Scrape=Air{}](int N) mutable
    {
        const double Speed=Soft(N,71*Ms)*Soft(272*Ms-N,183*Ms);
        Turn+=Tau*(179.+422.*Speed)/Rate;
        return Gain*Speed*(954.*std::sin(Turn)+2440.*Scrape.Band(Noise(N+1270),.039,.39));
    });
    Tap(Out,At+195,Pan,Gain*.52,1235.,true);
    Tap(Out,At+237,Pan,Gain*.24,1235.,true);
}

// Одну и ту же плёнку пускают дважды. Сохраняем исходные выдохи из №64
// и отскок ключа из №77. От стены приходит короткое отражение, дверь
// приглушает верх. Ветер на улице продолжается поверх обоих повторов.
inline const Pcm& BehindDoor()
{
    static const auto Print=[]
    {
        Pcm Source(96*ClipMs);
        Flask(Source,16,.22,.93);
        namespace Reel=PosadkaCinema::Foley;
        Pcm Laugh(Reel::PlayMs*96);
        Reel::Detail::Chuckle(Laugh);
        constexpr int In=Reel::LaughMs-100,Out=410,Count=810;
        static_assert(In+Count<=Reel::PlayMs && Out+Count<ClipMs);
        for (int I=0;I<Count*96;++I)
            Source[Out*96+I]=MixPcm(Source[Out*96+I],1.16*Laugh[In*96+I]);
        PosadkaLot::Foley::Key(Source,LeadMs);
        Pcm Echo(Source.size());
        for (int Ch:{0,1})
        {
            Air Door;
            for (int I=0;I<ClipMs*Ms;++I)
            {
                const int At=I*2+Ch;
                const double Wall=I>Ms*9 ? .16*Source[At-18*Ms]:0.;
                const double VoiceBand=Door.Band(Source[At]+Wall,.002,.49);
                Echo[At]=MixPcm(0,VoiceBand*(Ch ? 1.19:.91));
            }
        }
        return Echo;
    }();
    return Print;
}

inline void Listen(Pcm& Out)
{
    const auto& Clip=BehindDoor();
    for (int At:{StartMs,StartMs+PeriodMs})
        for (size_t I=0;I<Clip.size();++I)
        {
            auto& Sample=Out[At*96+I];
            Sample=MixPcm(Sample,Clip[I]);
        }
}
}

// Палец на боковой клавише телефона. Отдельный отклик не глушит повтор.
inline Detail::Pcm Click()
{
    Detail::Pcm Out(ClickMs*96);
    Detail::Place(Out,0,118,-.54,[Shell=Detail::Air{}](int N) mutable
    {
        const double Edge=Shell.Band(Detail::Noise(N-5703),.09,.85);
        return 6200.*Edge*(std::exp(-N/98.)+.47*std::exp(-std::abs(N-932.)/174.));
    });
    return Out;
}

inline Detail::Pcm Sound(const Take& V)
{
    const int Span=SpanMs(V);
    if (!Span) return {};
    auto Out=Detail::Outside(Span,int(V.Now)*574061+(V.WashCycle()%4096)*8191);
    using Detail::Tap;
    using Detail::Rustle;
    switch (V.Now)
    {
    case Phase::Entry:
        // Гравий у стойки, две чашки с разным наполнением и ложка.
        PosadkaLot::Foley::Detail::Step(Out,256,-.57,.92);
        PosadkaLot::Foley::Detail::Step(Out,724,-.43,.69);
        Rustle(Out,4918,667,.68,.74);
        Tap(Out,5450,.56,.41,737.,true);
        Tap(Out,5860,.28,.38,673.,true);
        Tap(Out,5897,.27,.17,1681.,true);
        Rustle(Out,8280,417,.47,.44);
        break;
    case Phase::Choice:case Phase::Review:
        Rustle(Out,1007+(V.WashCycle()%7)*214,717,-.48,.42);
        break;
    case Phase::Source:
        Rustle(Out,164,405,-.48,.51);
        // Держим телефон в руке, гасим экран или отправляем два файла.
        Tap(Out,695,-.41,.29,406.);
        if (V.Pick==2) Rustle(Out,840,457,-.54,.78);
        if (V.Pick==3) Tap(Out,1116,-.43,.21,439.);
        PosadkaLot::Foley::Detail::Step(Out,7990,.26,.68);
        Rustle(Out,8433,398,.37,.42);
        break;
    case Phase::Listen:Detail::Listen(Out);break;
    case Phase::After:
        Rustle(Out,113,437,-.31,.48);
        if (V.Pick!=2) Tap(Out,5898,-.51,.31,368.);
        // Движение шторки по пазу. Последний удар глушит уплотнитель.
        Rustle(Out,8150,423,.63,.88);
        for (int I=0;I<4;++I) Tap(Out,8180+I*95-I*I*5,.69,.19,151.,true);
        Tap(Out,8526,.66,.41,108.);
        break;
    default:break;
    }
    return Out;
}
}
