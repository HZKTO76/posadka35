// №22 «На запад». PCM16 LR 48 кГц. Только предметные шумы и автомобиль.
#pragma once
#include "PosadkaWardSound.h"
#include "PosadkaCafeStart.h"

namespace PosadkaWest
{
// Состояние живёт вместе с машиной. Фазы вспышек и фильтры сохраняются между
// блоками независимо от шага игры, без стыка повторяющегося WAV.
struct Cabin
{
    using Mode=PosadkaCafe::IgnitionNoise::Resonance;
    using Air=PosadkaCafe::WindowSound::Air;
    static constexpr int FramesPerBlock=960; // 20 мс
    using Block=std::array<int16_t,2*FramesPerBlock>;
    Mode Manifold{73.,.024},Panel{124.,.019},Shield{488.,.007},Floor{49.,.028};
    Air Wind,Wheel,Combustion;
    double Rpm=790.,Speed=0.,Cycle=.9,Burn=0.,Gain=0.,Alarm=0.,Sweep=0.,Horn=0.;
    int Index=0,Ignitions=0;

    void Render(Block& Out,double SpeedMs,bool Siren)
    {
        using namespace PosadkaCafe::WindowSound;
        const double Target=std::isfinite(SpeedMs) ? std::min(48.,std::abs(SpeedMs)):0.;
        for (int I=0;I<FramesPerBlock;++I)
        {
            Speed+=(Target-Speed)*.00022;
            // Последовательная смена передаточного числа. Короткий спад
            // оборотов, новая нагрузка на подушки, та же фаза коленвала.
            const double Ratio=Speed<6.6 ? 347.:Speed<12.3 ? 196.:Speed<19.1 ? 129.:Speed<29. ? 89.:67.;
            const double Demand=std::clamp(Speed*Ratio+190.,790.,3350.);
            Rpm+=(Demand-Rpm)*.00023;
            Cycle+=Rpm/(30.*Rate); // четыре цилиндра, два рабочих хода за оборот
            double Pulse=0.;
            if (Cycle>=1.)
            {
                Cycle-=1.;
                const double Pressure=1.+.105*Noise(Ignitions+113);
                Pulse=(2370.+.78*(Rpm-790.))*Pressure;
                Ignitions=(Ignitions+1)&0xffffff;
                Burn=Pulse;
            }
            Burn*=.995;
            const double Airflow=Wind.Band(Noise(Index+117814),.004,.096);
            const double Contact=Wheel.Band(Noise(Index+17461),.031,.35);
            const double Clatter=Combustion.Band(Noise(Index),.114,.72);
            const double Drive=Manifold.Step(Pulse)+.51*Panel.Step(Pulse)+
                .26*Shield.Step(Pulse)+.68*Burn*Clatter;
            const double Road=Floor.Step(.51*Pulse)+Speed*(184.*Airflow+89.*Contact);
            // Сирена за перегородкой. Разгон и выбег рупора без щелчка.
            Alarm=std::clamp(Alarm+(Siren ? 1./1440.:-1./2880.),0.,1.);
            double Warning=0.;
            if (Alarm>0.)
            {
                Sweep+=1./(1.14*Rate);
                if (Sweep>=1.) Sweep-=1.;
                const double Hz=752.+421.*(1.-std::abs(2.*Sweep-1.));
                Horn+=Hz/Rate;
                if (Horn>=1.) Horn-=1.;
                Warning=Alarm*(3720.*std::sin(Tau*Horn)+750.*std::sin(2.*Tau*Horn));
            }
            else Sweep=Horn=0.;
            Gain=std::min(1.,Gain+1./720.);
            Out[2*I]=Add(0,Gain*(.83*Drive+.64*Road+.73*Warning));
            Out[2*I+1]=Add(0,Gain*(.66*Drive+.83*Road+Warning));
            Index=(Index+1)&0xffffff;
        }
    }
};

namespace VanFoley
{
using namespace PosadkaCafe::WindowSound;
using PosadkaWard::Corridor::Material;
using PosadkaWard::Corridor::Rail;
using PosadkaWard::Corridor::Caster;
using PosadkaWard::Corridor::Fabric;
using PosadkaWard::Corridor::Rubber;

inline void Latch(Pcm& Out,int At,double Side,double Level)
{
    Place(Out,At,176,Side,[Level](int N)
    {
        return Level*(8120.*Impulses::At(Material().Latch,N)+
                      4350.*Impulses::At(Material().Steel,N-22*Ms)+
                      2930.*Impulses::At(Material().Sheet,N-41*Ms));
    });
}

inline Pcm Boarding()
{
    Pcm Out(2*Frames);
    static const PosadkaEncore::Detail::Sounds Van;
    // Две створки. Сначала отлипает уплотнитель, упор встаёт через секунду.
    Latch(Out,17,.74,.87);
    Rubber(Out,83,238,.63,.56);
    Place(Out,113,880,-.43,[Draft=Air{}](int N) mutable
    {
        return 3470.*Draft.Band(Noise(N),.004,.163)*Soft(N,318*Ms)*Soft(880*Ms-N,272*Ms);
    });
    Latch(Out,1000,-.79,1.09);
    Fabric(Out,1104,756,.44,3770.);
    // Небольшие ролики проходят ребристый настил, затем садятся в захват.
    Place(Out,1910,1492,.05,[Tread=Air{}](int N) mutable
    {
        return 5060.*Tread.Band(Noise(N+14123),.007,.237)*Soft(N,228*Ms)*Soft(1492*Ms-N,171*Ms);
    });
    int Wheel=0;
    for (int At:{2014,2273,2480,2646,2792,2935,3098,3304})
    {
        Caster(Out,At,-.63,.71);
        Caster(Out,At+(Wheel++%2 ? 23:36),.63,.58);
    }
    Rubber(Out,3188,279,.3,.76);
    Latch(Out,3500,-.46,1.39);
    Rail(Out,3539,.49,.69);
    Fabric(Out,3810,634,.82,4150.);
    Place(Out,4200,290,.79,[](int N){return .85*Van.Body[N];});
    Latch(Out,4241,.72,.49);
    Place(Out,4760,350,-.82,[](int N){return 1.34*Van.Door[N];});
    Place(Out,5190,350,.82,[](int N){return 1.55*Van.Door[N];});
    // Реле, скрежет шестерни под нагрузкой, первый устойчивый холостой ход.
    Latch(Out,5610,-.7,.52);
    Place(Out,5680,717,-.47,[Brushes=Air{},Phase=0.](int N) mutable
    {
        const double Speed=Soft(N,92*Ms)*(1.-.17*std::sin(Tau*N*6.5/Rate));
        Phase+=Tau*385.*Speed/Rate;
        return Soft(717*Ms-N,96*Ms)*(1940.*std::sin(Phase)+880.*std::sin(2.*Phase)+
            2970.*Brushes.Band(Noise(N+490),.09,.45));
    });
    Cabin Start;
    Start.Rpm=1310.;
    Cabin::Block Engine;
    for (int At=6240;At<7000;At+=20)
    {
        Start.Render(Engine,0.,false);
        for (int I=0;I<int(Engine.size());++I)
        {
            auto& Dest=Out[2*At*Ms+I];
            Dest=Add(Dest,Engine[I]*Soft((7000-At)*Ms-I/2-1,21*Ms));
        }
    }
    Out.resize(2*7000*Ms);
    return Out;
}
}

inline const std::vector<int16_t>& Loading()
{
    static const auto Samples=VanFoley::Boarding();
    return Samples;
}

inline std::vector<int16_t> Answer(int Pick)
{
    using namespace VanFoley;
    if (Pick<1 || Pick>3) return {};
    Pcm Out(2*700*Ms);
    if (Pick==2) Fabric(Out,46,545,.76,2780.);
    else
    {
        Rail(Out,51,.78,.94);
        if (Pick==3) Rail(Out,331,.78,.78); // та же пауза, что и в палате
    }
    return Out;
}
}
