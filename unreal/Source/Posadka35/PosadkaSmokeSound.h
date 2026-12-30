// №19–20. Предметные звуки и замкнутый шум двора. PCM16 LR, 48 кГц.
// Речи и музыки нет. В трубке Ромы тот же стартер Читырки, что в прологе.
#pragma once
#include "PosadkaCafeStart.h"
#include "PosadkaRowSound.h"

namespace PosadkaSmoke
{
enum class Cue { Ring, Roma, Neighbours, Bag, Fire, Signal, Cough, Safe, Ward };

namespace YardNoise
{
using namespace PosadkaCafe::WindowSound;
using PosadkaRow::Venue::Metal;
using PosadkaRow::Venue::Socket;

inline void Buzz(Pcm& Out,int At,int Span,double Side)
{
    Place(Out,At,Span,Side,[Span,Phase=0.](int N) mutable
    {
        const double Spinning=Soft(N,57*Ms)*Soft(Span*Ms-N,79*Ms);
        Phase+=Tau*151.*Spinning/Rate;
        const double Rotor=std::sin(Phase);
        const double Rattle=std::max(0.,Rotor-.54)*Noise(N+51997);
        return Spinning*(3690.*Rotor+1670.*std::sin(2.*Phase)+6240.*Rattle);
    });
}

inline void LineNoise(Pcm& Out,int At,int Span)
{
    Place(Out,At,Span,-.74,[Filter=Air{}](int N) mutable
    {
        return 942.*Filter.Band(Noise(N+913448),.041,.28);
    });
}

inline Pcm PhoneLine(bool Roma)
{
    Pcm Out(2*4800*Ms);
    Socket(Out,12,-.74,7330.);
    Place(Out,151,950,-.71,[](int N)
    {
        return 2860.*std::sin(Tau*425.*N/Rate)*Soft(N,26*Ms)*Soft(950*Ms-N,28*Ms);
    });
    Socket(Out,1147,-.73,6670.);
    LineNoise(Out,1152,3510);
    // Один и тот же канал связи. Ветка выбирает, что слышно на том конце.
    Pcm Far(Out.size());
    if (Roma)
    {
        PosadkaRow::Venue::DoorAndKeys(Far,1230,1.28);
        const auto Turn=PosadkaCafe::Crank(true);
        const auto Idle=PosadkaCafe::Running();
        Place(Far,2090,1090,.09,[&](int N){return Turn[N*2]*1.52;});
        Place(Far,3180,1300,.09,[&](int N){return Idle[N*2]*1.52;});
    }
    else
    {
        // Гудит усилитель, из колонки тянется наводка до рывка вилки.
        Place(Far,1271,1355,.06,[](int N)
        {
            const double Hum=Tau*50.*N/Rate;
            return (1820.*std::sin(Hum)+3230.*std::sin(2.*Hum)+830.*std::sin(4.*Hum))*Soft(N,77*Ms);
        });
        Place(Far,1891,693,-.45,[Lead=Air{}](int N) mutable
        {
            return 6510.*Lead.Band(Noise(N),.042,.28)*Soft(N,84*Ms);
        });
        for (int At:{2626,2697,3381,4019}) Socket(Far,At,.14,15900.);
        Place(Far,2626,434,.1,[](int N)
        {
            return 13100.*std::sin(Tau*86.*N/Rate)*std::exp(-N/3350.);
        });
        Place(Far,3685,778,.05,[Drag=Air{}](int N) mutable
        {
            return 12700.*Drag.Band(Noise(N+293),.019,.138)*Soft(N,75*Ms)*Soft(778*Ms-N,247*Ms);
        });
    }
    Place(Out,1200,3440,-.76,[&,Line=Air{}](int N) mutable
    {
        const int I=2*(1200*Ms+N);
        return 1.53*Line.Band(.5*(Far[I]+Far[I+1]),.037,.379);
    });
    Socket(Out,4679,-.73,6420.);
    return Out;
}

inline Pcm Zip()
{
    Pcm Out(2*1400*Ms);
    Place(Out,20,707,.65,[Cloth=Air{},Teeth=0.](int N) mutable
    {
        const double Pull=Soft(N,216*Ms)*Soft(707*Ms-N,198*Ms);
        Teeth+=Pull*235./Rate;
        if (Teeth>=1.) Teeth-=1.;
        const double Drag=Cloth.Band(Noise(N),.11,.78);
        return Pull*(1160.+8530.*std::exp(-Teeth*6.))*Drag;
    });
    Socket(Out,697,.75,7660.);
    Place(Out,833,249,.41,[](int N)
    {
        return 1.39*PosadkaRow::Venue::Car().Body[N]*Soft(249*Ms-N,121*Ms);
    });
    Place(Out,1013,350,-.66,[](int N){return 1.7*PosadkaRow::Venue::Car().Door[N];});
    return Out;
}

// Кольцевой источник шума. Прогрев с конца цикла сохраняет состояние
// фильтров на шве. Фазы низкого гула общие, треск и шипение разнесены.
inline Pcm Burn()
{
    constexpr int Period=4*Rate;
    Pcm Out(2*Period);
    Air Base,Hiss[2],Gust[2];
    for (int N=-Rate/5;N<Period;++N)
    {
        const int I=(N+Period)%Period;
        const double Roar=Base.Band(Noise(I),.004,.042);
        for (int C=0;C<2;++C)
        {
            const double W=Noise(I+Period*(C+1));
            const double Flame=Hiss[C].Band(W,.042,.29);
            const double Wind=std::clamp(1.+17.*Gust[C].Band(W,.0001,.0008),.6,1.52);
            if (N>=0) Out[2*N+C]=Add(0,Wind*(6930.*Roar+2190.*Flame));
        }
    }
    for (int K=0;K<129;++K)
    {
        const int Start=int((1.+Noise(7793+K))*.5*Period);
        const double Side=.68*Noise(972+K),Size=.5+.5*Noise(84881+K);
        const double Decay=std::exp(-1./(67.+Size*396.));
        double Volume=1660.+Size*5630.;
        Air Pop;
        for (int N=0;N<72*Ms;++N)
        {
            const double V=Volume*Pop.Band(Noise(3791*K+N),.022,.88)*Soft(N,11);
            Volume*=Decay;
            const int I=2*((Start+N)%Period);
            Out[I]=Add(Out[I],V*(1.-Side));
            Out[I+1]=Add(Out[I+1],V*(1.+Side));
        }
    }
    // Начинаем у тихого перехода через ноль, сохраняя непрерывность цикла.
    int Best=0,Min=1000000;
    for (int I=2;I<100*Ms;I+=2)
    {
        int Cost=0;
        for (int J=I-2;J<I+2;++J) Cost+=std::abs(int(Out[J]));
        if (Cost<Min) {Best=I;Min=Cost;}
    }
    std::rotate(Out.begin(),Out.begin()+Best,Out.end());
    return Out;
}

inline Pcm MetalGate()
{
    Pcm Out(2*650*Ms);
    for (int At:{40,318})
        Place(Out,At,310,.75,[At](int N)
        {
            const double V=Impulses::At(Metal().Sheet,N)+.34*Impulses::At(Metal().Latch,N-1027);
            return (At==40 ? 1.:.79)*(7170.*V+3890.*std::sin(Tau*113.*N/Rate)*std::exp(-N/2890.));
        });
    return Out;
}

inline Pcm Breath()
{
    Pcm Out(2*1200*Ms);
    // Вдох, два неровных выдоха с хрипом, шаг по гравию.
    Place(Out,8,244,.88,[In=Air{}](int N) mutable
    {
        return 3710.*In.Band(Noise(N+7103),.075,.43)*Soft(N,169*Ms);
    });
    for (int At:{232,629})
        Place(Out,At,397,.85,[At,Filter=Air{},Chest=Air{},Pulse=0.](int N) mutable
        {
            const double W=Noise(N+8701*At);
            const double Push=Soft(N,13*Ms)*Soft(397*Ms-N,319*Ms);
            Pulse+=Tau*(145.+82.*Push+32.*W)/Rate;
            const double Rush=Filter.Band(W,.068,.45);
            const double Throat=Chest.Band(W,.019,.086);
            return (At==232 ? 1.:.78)*Push*((7330.+1960.*std::sin(Pulse))*Rush+
                10320.*Throat+1130.*std::sin(Pulse)*Soft(N,108*Ms));
        });
    Place(Out,936,215,.73,[Dust=Air{}](int N) mutable
    {
        return 4220.*Dust.Band(Noise(N+2744),.04,.46)*Soft(215*Ms-N,205*Ms);
    });
    return Out;
}

inline Pcm Rescue()
{
    Pcm Out(2*2500*Ms);
    // Хлопок калитки. Сквозь шум шин нарастает сирена, затем шипят тормоза.
    Socket(Out,91,.54,10190.);
    Place(Out,119,2350,-.69,[Phase=0.,Road=Air{}](int N) mutable
    {
        const double Speed=Soft(N,1640*Ms);
        const double Siren=712.+243.*std::sin(Tau*1.73*N/Rate)-59.*Speed;
        Phase+=Tau*Siren/Rate;
        const double Wash=Road.Band(Noise(N),.007,.071);
        return Soft(N,150*Ms)*Soft(2350*Ms-N,321*Ms)*(.08+.92*Speed)*
            (3240.*std::sin(Phase)+862.*std::sin(2.*Phase)+8910.*Wash);
    });
    Place(Out,1840,625,-.34,[Valve=Air{}](int N) mutable
    {
        return 6910.*Valve.Band(Noise(N+12108),.24,.89)*Soft(N,21*Ms)*Soft(625*Ms-N,516*Ms);
    });
    return Out;
}
}

inline std::vector<int16_t> Sound(Cue Event)
{
    using namespace YardNoise;
    switch (Event)
    {
    case Cue::Ring:
    {
        Pcm Out(2*2000*Ms);
        for (int T:{7,380,1134,1507}) Buzz(Out,T,284,-.55);
        return Out;
    }
    case Cue::Roma: return PhoneLine(true);
    case Cue::Neighbours: return PhoneLine(false);
    case Cue::Bag: return Zip();
    case Cue::Fire:
    {
        static const auto Loop=Burn();
        return Loop;
    }
    case Cue::Signal: return MetalGate();
    case Cue::Cough: return Breath();
    case Cue::Safe: return Rescue();
    case Cue::Ward:
    {
        Pcm Out(2*3000*Ms);
        Buzz(Out,17,374,-.69);
        Buzz(Out,545,386,-.69);
        Socket(Out,1011,-.63,7320.);
        LineNoise(Out,1041,1892);
        for (int T:{1230,1969,2708})
            Place(Out,T,119,-.68,[](int N)
            {
                return 3530.*std::sin(Tau*1024.*N/Rate)*Soft(N,6*Ms)*Soft(119*Ms-N,28*Ms);
            });
        return Out;
    }
    }
    return {};
}
}
