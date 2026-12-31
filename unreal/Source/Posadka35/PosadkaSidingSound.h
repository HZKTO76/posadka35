// №46 «Старая смена». Микрофон в салоне Читырки у переезда.
// PCM16 LR 48 кГц. Отрывки из мастерской подаются отдельно, через №43.
#pragma once
#include "PosadkaWardSound.h"
#include "PosadkaWallSound.h"

namespace PosadkaSiding::Foley
{
enum class Event {Call,Hold,Card,Keep,Number,Lead,Reply,Gap};
inline constexpr int FirstJointMs=3000,LastJointMs=300,AxleGapMs=200;
inline constexpr int ReleaseMs=1200,HandOverMs=3500,PhoneMs=4900;

namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaWard::Corridor::Material;
using PosadkaWard::Corridor::Fabric;
using PosadkaEncore::Detail::Strike;

// В салоне с заглушённым мотором слышны шины на дороге и ветер в проёме.
// Перед последним вагоном слышен общий низкий гул состава. Дальний
// план ограничен полосой в 6 кГц, ближние контакты пишутся на 48 кГц.
inline Pcm Cabin(int Span,Event E)
{
    Pcm Out(Span*Ms*2);
    const int Seed=472721*(1+int(E));
    Air Wind[2],Road,Rail,Iron;
    int Previous[2]{};
    for (int I=10*Ms;I<=(Span-15)*Ms;I+=4)
    {
        const double Fade=.82*Soft(I-10*Ms,78*Ms)*Soft((Span-15)*Ms-I,141*Ms);
        const double Street=950.*Road.Band(Noise(Seed+I),.007,.13);
        double Rumble=0.;
        if (E==Event::Call || E==Event::Hold)
        {
            const double Load=E==Event::Call ? Soft(I-1100*Ms,2640*Ms):Soft(2870*Ms-I,2580*Ms);
            const double Railbed=Rail.Band(Noise(Seed+I+41617),.017,.099);
            const double Clatter=Iron.Band(Noise(Seed+I+55617),.15,.62);
            Rumble=Load*(2740.*Railbed+778.*Clatter);
        }
        for (int Ch:{0,1})
        {
            const double Draft=Wind[Ch].Band(Noise(Seed+2*I+Ch+30311),.032,.51);
            const int Next=int(Fade*(Street+633.*Draft+(Ch ? .74:1.)*Rumble));
            for (int J=0;J<4;++J)
                Out[2*(I+J)+Ch]=int16_t(Previous[Ch]+J*(Next-Previous[Ch])/4);
            Previous[Ch]=Next;
        }
    }
    return Out;
}

// Электростеклоподъёмник. Кромка проходит через резиновый уплотнитель,
// после снятия нагрузки слышен щелчок кнопки. Обе подошвы шуршат по щебню.
inline void Window(Pcm& Out)
{
    Place(Out,100,760,-.76,[Seal=Air{},Drive=0.](int N) mutable
    {
        const double T=Soft(N,72*Ms)*Soft(760*Ms-N,124*Ms);
        const double Rub=Seal.Band(Noise(N+15617),.067,.52);
        Drive+=Tau*(89.+58.*T+9.*Rub)/Rate;
        return T*(337.*std::sin(Drive)+118.*std::sin(5.*Drive)+1670.*Rub);
    });
    Place(Out,860,84,-.81,[](int N){return 4110.*Impulses::At(Material().Latch,N);});
    for (int At:{920,1500})
    {
        const bool Near=At==1500;
        Place(Out,At,365,Near ? -.79:-.51,[=,Sole=Air{}](int N) mutable
        {
            const double Stone=Sole.Band(Noise(N+At*331),.054,.45);
            const double Roll=Soft(N,28*Ms)*Soft(365*Ms-N,238*Ms);
            return (Near ? .83:.61)*(Roll*3260.*Stone+4410.*Impulses::At(Material().Latch,N)+
                2880.*Impulses::At(Material().Latch,N-116*Ms));
        });
    }
}

// Оси одной тележки проходят стык с интервалом 1,85 м / 9,25 м/с.
// На фоне отклика рельса слышно, как вслед за колёсами играет кузов.
// В Hold последняя тележка уходит от окна, визг колодок опускается по тону.
inline void Freight(Pcm& Out,bool Last)
{
    static const auto Joint=[]
    {
        std::array<float,368*Ms> Wave{};
        Strike(Wave,0,116.,.049,3810.);
        Strike(Wave,0,437.,.031,2960.);
        Strike(Wave,0,963.,.019,1380.);
        Strike(Wave,34*Ms,71.,.078,2190.);
        Strike(Wave,51*Ms,295.,.049,1430.);
        for (int I=0;I<Impulses::Size;++I) Wave[I]+=Material().Sheet[I]*4480.f;
        return Wave;
    }();
    for (int Axle:{0,1})
    {
        const int At=(Last ? LastJointMs:FirstJointMs)+Axle*AxleGapMs;
        const double Side=Last ? .41+.21*Axle:-.62+.13*Axle;
        const double Gain=Last ? .81-.20*Axle:.82-.09*Axle;
        Place(Out,At,368,Side,[=](int N){return Gain*Joint[N];});
        Place(Out,At+58,368,-Side,[=](int N){return .17*Gain*Joint[N];});
    }
    if (Last)
        Place(Out,615,2085,.69,[AirBrake=Air{},Flange=0.](int N) mutable
        {
            const double Drag=Soft(N,247*Ms)*Soft(2085*Ms-N,1640*Ms);
            const double Grain=AirBrake.Band(Noise(N+49022),.15,.66);
            Flange+=Tau*(1837.-.0024*N+88.*Grain)/Rate;
            return .79*Drag*(213.*std::sin(Flange)+119.*std::sin(2.34*Flange)+1410.*Grain);
        });
}

// Пружина слота, лёгкий отскок карты и скольжение по ладони.
// При отказе диктофон остаётся под курткой, защёлки не слышно.
inline void Recorder(Pcm& Out,bool Return)
{
    Fabric(Out,384,689,.39,2200.);
    if (!Return)
    {
        Fabric(Out,ReleaseMs,851,.55,3680.);
        Fabric(Out,2328,490,.46,2410.);
        Place(Out,2390,117,.48,[Lining=0.](int N) mutable
        {
            Lining+=.086*(Impulses::At(Material().Latch,N)-Lining);
            return 10400.*Lining;
        });
        return;
    }
    Place(Out,ReleaseMs,170,.46,[](int N)
    {
        return 7540.*Impulses::At(Material().Latch,N)+
            6310.*Impulses::At(Material().Steel,N-29*Ms)+
            4410.*Impulses::At(Material().Latch,N-81*Ms);
    });
    Fabric(Out,1540,522,.34,2110.);
    Fabric(Out,2500,558,.26,2780.);
    Fabric(Out,3020,669,-.48,3030.);
    Place(Out,HandOverMs,142,-.6,[](int N)
    {
        return 7060.*Impulses::At(Material().Latch,N)+2540.*Impulses::At(Material().Sheet,N-41*Ms);
    });
    Fabric(Out,4096,470,-.52,1690.);
}

// Два коротких импульса вибромотора. На разгоне и выбеге меняется
// частота. Удар корпуса о пластик слышен только вблизи верхней точки.
inline void Contact(Pcm& Out)
{
    Fabric(Out,487,518,-.49,1790.);
    for (int At:{PhoneMs,PhoneMs+400})
        Place(Out,At,241,.41,[=,Rotor=0.](int N) mutable
        {
            const double Run=Soft(N,34*Ms)*Soft(241*Ms-N,68*Ms);
            Rotor+=Tau*(72.+94.*Run)/Rate;
            const double Eccentric=std::sin(Rotor);
            const double Touch=std::max(0.,Eccentric-.59)*Noise(N+At);
            return .91*Run*(2020.*Eccentric+810.*std::sin(2.*Rotor)+5830.*Touch);
        });
    Fabric(Out,5502,454,.34,2230.);
}
}

// В №43 стук в ответ идёт на 1,62 с. Если поставить целый дубль
// в очередь, на последнем кадре первой реплики игрок уже услышит ответ.
// До середины всегда звучит один и тот же фрагмент без ответа. Вторую
// половину ставим в очередь, только когда окно отмены действительно прошло.
inline std::vector<int16_t> Tape(Event E)
{
    namespace W=PosadkaWall::Foley;
    const auto Track=W::Sound(E==Event::Reply ? W::Event::Full:W::Event::Edit);
    constexpr int Frames=2*48000,Fade=384;
    constexpr int StartMs=580+W::Detail::ReplyMs-W::Detail::KeysMs+160-159;
    static_assert(StartMs>0 && StartMs<2000);
    const int Start=E==Event::Lead ? 0:48*StartMs;
    std::vector<int16_t> Clip(2*Frames);
    for (int I=0;I<Frames;++I)
    {
        const double Weight=double(std::min({I,Frames-1-I,Fade}))/Fade;
        for (int C=0;C<2;++C) Clip[2*I+C]=int16_t(Weight*Track[2*(Start+I)+C]);
    }
    return Clip;
}

inline std::vector<int16_t> Sound(Event E)
{
    if (E<Event::Call || E>Event::Gap) return {};
    if (E>=Event::Lead) return Tape(E);
    auto Out=Detail::Cabin(E==Event::Hold ? 4000:6000,E);
    switch (E)
    {
    case Event::Call:Detail::Window(Out); Detail::Freight(Out,false);break;
    case Event::Hold:Detail::Freight(Out,true);break;
    case Event::Card:Detail::Recorder(Out,true);break;
    case Event::Keep:Detail::Recorder(Out,false);break;
    case Event::Number:Detail::Contact(Out);break;
    default:break;
    }
    return Out;
}
}
