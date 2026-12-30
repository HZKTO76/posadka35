// №21 «Палата с видом». Оригинальные шумы 48 кГц, PCM16 LR, без речи и музыки.
// Обе дорожки используют одну временную шкалу. На пятой секунде меняется хват.
#pragma once
#include "PosadkaCafeFoley.h"

namespace PosadkaWard
{
namespace Corridor
{
using namespace PosadkaCafe::WindowSound;
using PosadkaEncore::Detail::Strike;
constexpr int Length=7000*Ms;

inline const Impulses& Material()
{
    static const Impulses M;
    return M;
}

inline void Fabric(Pcm& Out,int At,int Span,double Side,double Level)
{
    Place(Out,At,Span,Side,[=,Sleeve=Air{}](int N) mutable
    {
        const double Airflow=Sleeve.Band(Noise(N+397*At),.033,.39);
        const double Folds=1.+.28*std::sin(N*.0017)+.16*std::sin(N*.0044);
        return Level*Soft(N,Span*Ms/5)*Soft(Span*Ms-N,Span*Ms/2)*Airflow*Folds;
    });
}

// Холодная трубка с мягкой накладкой, затем дребезг фиксатора.
// Раннее отражение от противоположной стены коридора.
inline void Rail(Pcm& Out,int At,double Side,double Force)
{
    std::array<float,242*Ms> Hit{};
    Strike(Hit,0,174,.026,4190.);
    Strike(Hit,0,539,.039,2410.);
    Strike(Hit,0,1178,.014,1940.);
    Strike(Hit,0,2731,.007,1180.);
    for (int I=0;I<int(Hit.size());++I)
        Hit[I]+=float(2390.*Impulses::At(Material().Latch,I)+
                     2360.*Impulses::At(Material().Steel,I-17*Ms));
    Place(Out,At,242,Side,[&](int N){return Force*Hit[N];});
    Place(Out,At+34,242,-Side,[&](int N){return .18*Force*Hit[N];});
}

inline void Reception(Pcm& Out)
{
    // Вентиляция в глубине и гул светильника. Монитор из телефонного звонка
    // №20 слышен в соседней палате, затем дверь между нами прикрывают.
    for (int C=0;C<2;++C)
    {
        Air Vent;
        for (int N=0;N<Length;++N)
        {
            const double NoiseBed=Vent.Band(Noise(N+391771*C),.006,.081);
            const double Door=1.-.48*Soft(N-1695*Ms,218*Ms);
            const double Phase=Tau*99.86*N/Rate+C*.48;
            const double Hum=136.*std::sin(Phase)+58.*std::sin(2.*Phase);
            Out[2*N+C]=Add(0,Door*(1410.*NoiseBed+Hum));
        }
    }
    for (int At:{230,969,1708})
        Place(Out,At,119,-.69,[At](int N)
        {
            const double Level=At==1708 ? 770.:1590.;
            return Level*std::sin(Tau*1024.*N/Rate)*Soft(N,6*Ms)*Soft(119*Ms-N,28*Ms);
        });
    Fabric(Out,116,713,-.48,1720.);
    Fabric(Out,857,257,.63,2600.);
    Rail(Out,1150,.84,1.06);
    Rail(Out,1430,.84,.81);
    // Край одеяла чуть сдвигается под репликой.
    Fabric(Out,2210,860,.34,534.);
}

// Хлопки за остеклением тамбура. Приходы от фасада и потолка всё глуше.
inline void Outside(Pcm& Out,int At,double Level)
{
    for (int Delay:{0,74,137})
    {
        const double Gain=Level*(Delay==0 ? 1.:Delay==74 ? .37:.18);
        Place(Out,At+Delay,789,Delay==74 ? .36:-.84,
            [=,Glass=Air{},Tail=Air{}](int N) mutable
        {
            const double Input=Noise(At*71+N);
            const double Attack=Glass.Band(Input,.028,Delay ? .16:.34);
            const double Echo=Tail.Band(Input,.007,.106);
            return Gain*(14620.*Attack*std::exp(-N/490.)+8380.*Echo*std::exp(-N/6890.)+
                         3260.*std::sin(Tau*97.*N/Rate)*std::exp(-N/1990.));
        });
    }
}

inline void Rubber(Pcm& Out,int At,int Span,double Side,double Level)
{
    Place(Out,At,Span,Side,[=,Slip=Air{},Phase=0.](int N) mutable
    {
        const double Load=Soft(N,Span*Ms/6)*Soft(Span*Ms-N,Span*Ms/2);
        const double Grain=Slip.Band(Noise(N+At*13),.081,.61);
        Phase+=Tau*(543.+482.*Load+99.*Grain+42.*std::sin(N*.003))/Rate;
        return Level*Load*(1840.*std::sin(Phase)+716.*std::sin(2.*Phase)+2710.*Grain);
    });
}

// Резиновая шина проходит шов раньше, чем выбирается люфт в поворотной вилке.
inline void Caster(Pcm& Out,int At,double Side,double Force)
{
    Place(Out,At,168,Side,[=](int N)
    {
        return Force*(6200.*std::sin(Tau*89.*N/Rate)*std::exp(-N/1370.)+
            3710.*Impulses::At(Material().Latch,N-394)+1330.*Impulses::At(Material().Sheet,N-925));
    });
}

inline Pcm Common()
{
    // Place ограничивает событие размером окна из PosadkaCafeFoley.
    Pcm Out(2*Frames);
    Reception(Out);
    Outside(Out,3254,1.);
    Outside(Out,3733,.69);
    Outside(Out,3982,.47);
    Rubber(Out,3290,157,.58,.72);
    Caster(Out,3450,.35,1.87);
    Caster(Out,3474,-.35,1.06);
    Rail(Out,3501,-.18,.87);
    // Передняя пара упёрлась в кромку. Резина скользит, подпружиненная
    // педаль тормоза возвращается, Утюг тянется за левым поручнем.
    Rubber(Out,3622,346,.69,.86);
    Fabric(Out,3920,925,-.79,3780.);
    Place(Out,4190,186,.41,[](int N)
    {
        return 5190.*Impulses::At(Material().Latch,N)+3470.*Impulses::At(Material().Steel,N-42*Ms);
    });
    Rubber(Out,4425,489,.42,.55);
    return Out;
}

inline void Roll(Pcm& Out,bool Caught)
{
    const int At=Caught ? 5690:6050,Span=6950-At;
    // Окружность колеса диаметром 15 см из Gurney. При наборе скорости
    // неровность на беговой дорожке ощущается чаще.
    for (int C=0;C<2;++C)
        Place(Out,At,Span,C ? .65:-.65,[=,Road=Air{},Turn=.29*C](int N) mutable
        {
            const double Speed=Soft(N,281*Ms);
            Turn+=1.73*Speed/(.075*Tau*Rate);
            const double Wobble=1.+.37*std::sin(Tau*Turn);
            return 4190.*Wobble*Speed*Road.Band(Noise(N+33947*C),.017,.206);
        });
    // Два колеса одной оси проходят шов с небольшим сдвигом.
    for (int Delay:{85,403,642,831,1004})
    {
        if (Delay+192>=Span) break;
        Caster(Out,At+Delay,-.51,.59);
        Caster(Out,At+Delay+18,.51,.39);
    }
    Rubber(Out,At+443,198,.53,.48);
}

inline Pcm Finish(Pcm Out,bool Caught)
{
    if (Caught)
    {
        Fabric(Out,5080,306,-.87,4860.);
        Rail(Out,5123,-.74,.71);
        Rubber(Out,5212,195,-.65,.92);
    }
    else
    {
        // Кисть соскользнула, металлическая рама ушла вправо.
        // Медбрат подбегает и ловит второй край. Не добавляем голос.
        Rail(Out,5080,-.83,1.38);
        Caster(Out,5201,.68,1.58);
        Rubber(Out,5261,397,.47,1.17);
        Fabric(Out,5360,514,.82,5450.);
        Rail(Out,5654,.77,.95);
    }
    const int Breath=Caught ? 5437:5844;
    Place(Out,Breath,728,-.56,[Exhale=Air{}](int N) mutable
    {
        const double W=Exhale.Band(Noise(92140+N),.013,.189);
        return 5930.*W*Soft(N,83*Ms)*Soft(728*Ms-N,574*Ms);
    });
    Roll(Out,Caught);
    for (int N=0;N<Length;++N)
    {
        const double Fade=Soft(N-Ms,39*Ms)*Soft(Length-N-Ms-1,99*Ms);
        for (int C=0;C<2;++C)
            Out[2*N+C]=Add(0,Fade*Out[2*N+C]);
    }
    Out.resize(2*Length);
    return Out;
}

// Одну общую дорожку и обе концовки готовим до решения. В кадре захвата
// останется только поставить нужный фрагмент в очередь, без синтеза и склейки.
struct Tracks
{
    Pcm Lead;
    std::array<Pcm,2> Ends;
    Tracks()
    {
        constexpr int CutAt=2*5000*Ms;
        const auto Base=Common();
        for (const bool Caught:{false,true})
        {
            const auto Full=Finish(Base,Caught);
            if (!Caught) Lead.assign(Full.begin(),Full.begin()+CutAt);
            Ends[Caught].assign(Full.begin()+CutAt,Full.end());
        }
    }
};

inline const Tracks& Reel()
{
    static const Tracks Mix;
    return Mix;
}
}

inline std::vector<int16_t> Sound(bool Caught)
{
    const auto& Mix=Corridor::Reel();
    const auto& End=Mix.Ends[Caught];
    std::vector<int16_t> Out;
    Out.reserve(Mix.Lead.size()+End.size());
    Out.insert(Out.end(),Mix.Lead.begin(),Mix.Lead.end());
    Out.insert(Out.end(),End.begin(),End.end());
    return Out;
}
}
