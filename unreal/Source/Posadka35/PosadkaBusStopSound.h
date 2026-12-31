// №54 «До звонка». Стерео PCM16 LR, 48 кГц. Улица и движение жёлтого автобуса.
#pragma once
#include "PosadkaBusStopRun.h"
#include "PosadkaBusStopProps.h"
#include "PosadkaMarketSound.h"
#include "PosadkaSoundcheckSound.h"

namespace PosadkaBusStop::Foley
{
inline constexpr int HissMs=120,ShutMs=int(Street::ShutAt*1000.+.5),StartMs=int(Street::MoveAt*1000.+.5),GearMs=5500;
inline constexpr int CheckMs=690,ShutterMs=680;
namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaEncore::Detail::Strike;
using PosadkaMarket::Foley::Detail::Rustle;
using PosadkaMarket::Foley::Detail::Tap;
using PosadkaSoundcheck::Foley::Detail::Click;
using PosadkaWard::Corridor::Fabric;

// Холодный ветер под навесом, дальняя полоса и шорох шин автобуса.
// На 8 кГц считаем только низкий фон. Для шин берём путь передней оси из сцены.
inline Pcm Road(int Span,Phase P)
{
    Pcm Out(2*Span*Ms);
    const int Seed=9713*(int(P)+1);
    Air Gust[2],Far,Tyres;
    double Previous[2]{};
    for (int N=8*Ms;N<=(Span-10)*Ms;N+=6)
    {
        const bool Rolling=P==Phase::Depart && N>=StartMs*Ms;
        const double Y=Rolling ? BusPlace(double(N)/Rate,Street::FrontAxle).Y:0.;
        const double Pan=Y/(400.+Y);
        const double Roll=Rolling ? Soft(N-StartMs*Ms,2120*Ms)*(1.-Pan):0.;
        const double Wheel=Roll*3380.*Tyres.Band(Noise(N+Seed+917),.038,.78);
        const double Fade=Soft(N-8*Ms,115*Ms)*Soft((Span-10)*Ms-N,163*Ms);
        const double Lane=1190.*Far.Band(Noise(N+Seed),.009,.166);
        for (int K:{0,1})
        {
            const double Wind=876.*Gust[K].Band(Noise(Seed+N+2741+K*1277),.024,.32);
            const double Next=Fade*(Wind+Lane*(K ? .69:1.)+Wheel*(K ? 1.:1.-.67*Pan));
            for (int J=0;J<6;++J) Out[2*(N+J)+K]=int16_t(Previous[K]+(Next-Previous[K])*J/6.);
            Previous[K]=Next;
        }
    }
    return Out;
}

// Четырёхцилиндровый дизель за задней осью, две вспышки за оборот.
// Глубина и панорама берутся из позиции кузова в момент отдельной вспышки.
inline void Diesel(Pcm& Out,int Span,bool Leave)
{
    constexpr int Duration=68;
    static const auto Pulse=[]
    {
        std::array<float,Duration*Ms> Wave{};
        Strike(Wave,0,81.,.022,1710.);
        Strike(Wave,0,165.,.019,849.);
        Strike(Wave,0,539.,.009,682.);
        Strike(Wave,0,1847.,.002,464.);
        Air Valve;
        for (int N=0;N<14*Ms;++N)
            Wave[N]+=float(Soft(14*Ms-N,14*Ms)*4260.*Valve.Band(Noise(N+11357),.026,.45));
        return Wave;
    }();
    constexpr double Force[]={1.,.79,.97,.89};
    int Fire=0;
    for (double Time=23.;Time+Duration<Span-9;)
    {
        const int At=int(Time);
        const double Y=BusPlace(Leave ? Time*.001:0.,Street::Hull).Y-356.;
        const double Distance=std::hypot(400.,Y);
        const double Side=Y/Distance;
        const double Pull=Leave ? Soft(At-StartMs+230,710):0.;
        const double Change=Soft(At-GearMs+180,297);
        const double Clutch=Soft(231-std::abs(At-GearMs),165);
        const double Rpm=795.+Pull*(393.+842.*Soft(At-StartMs,GearMs-StartMs)-763.*Change+
            521.*Soft(At-GearMs,2530));
        const double Gas=Pull*(1.-.73*Clutch);
        const double Fade=Soft(At,94)*Soft(Span-At-Duration,143);
        const double Level=(.68+.27*Gas)*Force[Fire++%4]*Fade*400./Distance;
        Place(Out,At,Duration,Side,[=](int N){return Level*Pulse[N];});
        Time+=30000./Rpm+.43*Noise(At+317);
    }
}

// Отдельные створки с общим приводом. Шипение начинается с первой,
// замки щёлкают при закрытии каждой. В конце отпускается пневмотормоз.
inline void Door(Pcm& Out)
{
    const auto Vent=[&](int At,int Length,double Side,double Gain)
    {
        Place(Out,At,Length,Side,[=,Jet=Air{}](int N) mutable
        {
            const double Burst=.29+.71*Soft(437*Ms-N,437*Ms);
            return Gain*Burst*Soft(N,12*Ms)*Soft(Length*Ms-N,124*Ms)*
                Jet.Band(Noise(N+At*43),.11,.92);
        });
    };
    Vent(HissMs,ShutMs-HissMs,.4,5940.);
    Tap(Out,ShutMs-60,.47,.68,129.);
    Tap(Out,ShutMs,.21,.83,103.);
    Click(Out,ShutMs+19,.24,4580.);
    Vent(StartMs-197,357,-.53,3750.);
}
}

inline std::vector<int16_t> Sound(const Take& V)
{
    using namespace Detail;
    if (!V.Audible()) return {};
    const int Span=V.DurationMs();
    auto Out=Road(Span,V.Now);
    Diesel(Out,Span,V.Now==Phase::Depart);
    switch (V.Now)
    {
    case Phase::Entry:
        Fabric(Out,183,598,-.41,3140.);
        Tap(Out,891,-.31,.62,187.);
        Rustle(Out,2329,616,.52,.61);
        break;
    case Phase::Check:
        // Царёв указывает на бумагу слева, Утюг касается телефона справа.
        if (V.Seal && !V.Call)
        {
            Rustle(Out,CheckMs-124,843,-.32,.82);
            Tap(Out,CheckMs,-.33,.48,175.);
        }
        else
        {
            Fabric(Out,174,497,.38,2620.);
            Tap(Out,CheckMs,.33,.59,275.);
            if (V.Call) Click(Out,CheckMs+85,.31,4510.);
        }
        break;
    case Phase::Answer:
        Tap(Out,72,.32,.57,258.);
        if (V.Pick==3 && !V.Call) Rustle(Out,463,871,-.41,.72);
        else if (V.Pick==2 || V.Pick==3) Click(Out,632,.29,4740.);
        else Fabric(Out,763,410,.41,2680.);
        break;
    case Phase::Miss:
        Tap(Out,46,.32,.52,202.);
        Fabric(Out,457,364,.38,3060.);
        break;
    case Phase::Depart:
        Door(Out);
        // Успешный снимок после фокусировки. В простом ожидании затвора нет.
        if (V.Pick>1)
        {
            Click(Out,ShutterMs,.34,7890.);
            Click(Out,ShutterMs+39,.34,5020.);
        }
        Fabric(Out,6382,571,-.4,2700.);
        break;
    default:break;
    }
    return Out;
}
}
