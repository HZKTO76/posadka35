// «Долг». Полные дубли от нажатия, 6 секунд PCM16 LR на 48 кГц.
// Звук привязан к самому действию. Музыка и голос в дубли не входят.
#pragma once
#include "PosadkaChapterSound.h"
#include <vector>

namespace PosadkaDebt
{
namespace WorkshopAudio
{
using PosadkaFirst::FoleyDetail::Noise;
using PosadkaFirst::FoleyDetail::Soft;
using PosadkaFirst::FoleyDetail::Impulses;
using PosadkaFirst::FoleyDetail::Rate;
using PosadkaFirst::FoleyDetail::Add;
using Pcm=std::vector<int16_t>;
constexpr int Ms=Rate/1000,Frames=6*Rate;
constexpr double Tau=6.283185307179586;

struct Band
{
    double Slow=0.,Fast=0.;
    double Step(double X,double Lo,double Hi)
    {
        Slow+=Lo*(X-Slow);
        Fast+=Hi*(X-Fast);
        return Fast-Slow;
    }
};

// У близкого к уху источника меньше задержка и громче прямой звук.
template<class Voice>
inline void Spot(Pcm& Out,int At,int Duration,double Pan,Voice Sample)
{
    const int L=int(25.*std::max(0.,Pan)),R=int(25.*std::max(0.,-Pan));
    const int Count=std::min(Duration*Ms,Frames-At*Ms-std::max(L,R));
    for (int N=0;N<Count;++N)
    {
        const int I=N+At*Ms;
        const double V=Sample(N)*Soft(N,7)*Soft(Count-1-N,Ms*5);
        auto& Left=Out[2*(I+L)];
        auto& Right=Out[2*(I+R)+1];
        Left=Add(Left,(1.-L*.018)*V);
        Right=Add(Right,(1.-R*.018)*V);
    }
}

inline void Wrench(Pcm& Out,int At,double Pan,int Bursts)
{
    static const Impulses Hit;
    const int Start=At-420;
    // Впуск, разгон ротора, серия ударов с ростом нагрузки и сброс давления.
    Spot(Out,Start,635,Pan,[Phase=0.,Hose=Band{},Start](int N) mutable
    {
        const double Air=Hose.Step(Noise(N+Start*Ms),.13,.79);
        const double Run=Soft(N,162*Ms)*Soft(399*Ms-N,281*Ms);
        Phase+=Tau*(172.+949.*Run)/Rate;
        const double Vent=Soft(N-450*Ms,21*Ms)*Soft(635*Ms-N,153*Ms);
        return Run*(1150.*std::sin(Phase)+3310.*Air)+Vent*1690.*Air;
    });
    for (int J=0;J<Bursts;++J)
    {
        const int Age=133+21*J+J*J;
        Spot(Out,Start+Age,85,Pan,[J](int N)
        {
            return (2880.+140.*J)*Hit.Sheet[N]+1710.*Hit.Latch[N];
        });
    }
    // Щелчок ограничителя и два ранних отражения от стен бокса.
    const auto Stop=[](int N)
    {
        return 11300.*Hit.Latch[N]+8620.*Hit.Steel[N]+3720.*Impulses::At(Hit.Sheet,N-194);
    };
    Spot(Out,At,85,Pan,Stop);
    Spot(Out,At+16,85,-.91,[&](int N){return .22*Stop(N);});
    Spot(Out,At+39,85,.87,[&](int N){return .12*Stop(N);});
}

inline Pcm Bay()
{
    Pcm Out(2*Frames);
    // Поршень компрессора с ремённым приводом. К концу набрано давление.
    Spot(Out,0,6000,-.68,[Pump=Band{},Phase=0.](int N) mutable
    {
        const double Air=Pump.Step(Noise(N+729442),.008,.193);
        Phase+=Tau*(23.75+.22*Air-17.*Soft(N-5070*Ms,560*Ms))/Rate;
        const double Piston=std::sin(Phase);
        return Soft(N,85*Ms)*Soft(5630*Ms-N,612*Ms)*
            (381.*std::sin(2.*Phase)+299.*std::sin(4.*Phase)+Air*(1480.+1320.*Piston));
    });
    Spot(Out,0,6000,.81,[Fan=Band{}](int N) mutable
    {
        return Soft(N,88*Ms)*Soft(Frames-N,271*Ms)*Fan.Step(Noise(N+5402),.003,.075)*2210.;
    });
    Wrench(Out,1200,.51,7);
    Wrench(Out,2850,.18,6);
    Wrench(Out,4500,-.23,8);
    Spot(Out,5080,634,-.63,[Valve=Band{}](int N) mutable
    {
        return Soft(N,11*Ms)*Soft(634*Ms-N,622*Ms)*Valve.Step(Noise(N+18331),.21,.84)*2450.;
    });
    return Out;
}

inline void Receipt(Pcm& Out,int At)
{
    static const Impulses Cash;
    // Протяжка ленты, зубья ножа, короткое движение бумаги в пальцах.
    Spot(Out,At-381,361,.58,[Feed=Band{},Phase=0.,At](int N) mutable
    {
        const double Step=Soft(N,39*Ms)*Soft(361*Ms-N,56*Ms);
        Phase+=Tau*(163.+Step*174.)/Rate;
        return Step*(485.*std::sin(Phase)+391.*std::sin(3*Phase)+
            1640.*Feed.Step(Noise(N+At*Ms),.18,.73));
    });
    Spot(Out,At,85,.59,[](int N)
    {
        return 11500.*Cash.Latch[N]+4730.*Cash.Sheet[N]+3610.*Impulses::At(Cash.Latch,N-736);
    });
    Spot(Out,At+162,602,-.37,[Paper=Band{},Fold=0.,At](int N) mutable
    {
        const double X=Noise(N+At*Ms+194397);
        Fold+=.003*(X-Fold);
        const double Slide=Soft(N,31*Ms)*Soft(277*Ms-N,141*Ms);
        const double Crease=Soft(N-309*Ms,17*Ms)*Soft(602*Ms-N,261*Ms);
        return (Slide+.77*Crease)*(1650.+23310.*std::abs(Fold))*Paper.Step(X,.16,.86);
    });
}

// Товарняк за переездом. Воздух открывает клапан, мембрана набирает
// давление. Изменение скорости относительно слушателя слышно и в отражениях.
inline void Horn(Pcm& Out)
{
    constexpr int Begin=2700,Duration=1460;
    std::vector<float> Direct(Duration*Ms);
    Band Breath;
    double Phase=0.;
    for (int I=0;I<int(Direct.size());++I)
    {
        const double Air=Breath.Step(Noise(I+1078213),.022,.28);
        const double Gate=Soft(I,14*Ms)*Soft(Duration*Ms-1-I,179*Ms);
        const double Hz=366.+14.*Soft(I,86*Ms)-23.*Soft(I-153*Ms,1132*Ms)+Air*6.;
        Phase+=Tau*Hz/Rate;
        const double Reed=std::sin(Phase)+.38*std::sin(2.*Phase+.53)+.19*std::sin(3.*Phase+.18);
        Direct[I]=float(Gate*(4650.*Reed+1290.*Air+650.*std::sin(Phase*4.019)));
    }
    Spot(Out,Begin,Duration,-.39,[&](int N){return Direct[N];});
    const auto Echo=[&](int Delay,double Gain,double Pan)
    {
        Spot(Out,Begin+Delay,Duration,Pan,[&Direct,Gain,Filter=0.](int N) mutable
        {
            Filter+=.095*(Direct[N]-Filter);
            return Gain*Filter;
        });
    };
    Echo(186,.31,.87);
    Echo(369,.19,-.79);
    Echo(573,.105,.43);
}

inline Pcm Pavement()
{
    Pcm Out(2*Frames);
    Band Road,Wind,Left,Right;
    for (int I=0;I<Frames;++I)
    {
        const double Gate=Soft(I,99*Ms)*Soft(Frames-1-I,341*Ms);
        const double Pass=Soft(I-144*Ms,2150*Ms);
        const double Near=Soft(I,971*Ms)*Soft(2450*Ms-I,1348*Ms);
        const double Tyres=(1230.+3870.*Near)*Road.Step(Noise(I+73082),.007,.119);
        const double Gust=2640.*Wind.Step(Noise(I+407351),.003,.041);
        Out[2*I]=Add(0,Gate*(Gust+(1.-.62*Pass)*Tyres+1160.*Left.Step(Noise(I),.011,.141)));
        Out[2*I+1]=Add(0,Gate*(Gust+(.38+.62*Pass)*Tyres+1160.*Right.Step(Noise(I+831922),.011,.141)));
    }
    Receipt(Out,1230);
    Horn(Out);
    Receipt(Out,4650);
    return Out;
}
}

inline const std::vector<int16_t>& Garage()
{
    static const auto Mix=WorkshopAudio::Bay();
    return Mix;
}
inline const std::vector<int16_t>& Station()
{
    static const auto Mix=WorkshopAudio::Pavement();
    return Mix;
}

// Короткая заставка для сходки из трёх записанных шумов. Только эффекты.
inline std::vector<int16_t> Ident(int Marks)
{
    using namespace WorkshopAudio;
    const auto& Track=Garage();
    const auto Backup=PosadkaChapters::RoofReply(false);
    constexpr int Part=690*Ms;
    Pcm Mix(2*3*Part);
    for (int J=0;J<3;++J)
    {
        const bool Cut=(Marks&(1<<J))!=0;
        const int From=Cut ? (1200+1650*J-55)*Ms:0;
        const auto& Source=Cut ? Track:Backup;
        for (int I=0;I<Part && 2*(From+I)+1<int(Source.size());++I)
        {
            const double Fade=Soft(I,12*Ms)*Soft(Part-1-I,50*Ms);
            for (int C=0;C<2;++C)
                Mix[2*(Part*J+I)+C]=int16_t(Fade*Source[2*(From+I)+C]);
        }
    }
    return Mix;
}
}
