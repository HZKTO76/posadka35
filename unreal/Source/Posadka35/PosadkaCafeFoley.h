// Окно кофейни. Звуки собираются по отсчётам от склейки, без музыки и реплик.
#pragma once
#include "PosadkaChapterSound.h"

namespace PosadkaCafe
{
namespace WindowSound
{
using PosadkaEncore::Detail::Ms;
using PosadkaEncore::Detail::Rate;
using PosadkaEncore::Detail::Noise;
using PosadkaEncore::Detail::Soft;
using PosadkaFirst::FoleyDetail::Impulses;
using PosadkaFirst::FoleyDetail::Add;
using Pcm=std::vector<int16_t>;
constexpr int Frames=10*Rate;
constexpr int Cut=6350;
constexpr double Tau=6.283185307179586;

// Панорама близких предметов. В дальнее ухо звук приходит тише и позже.
// Огибающая у источника общая, включая последние миллисекунды затухания.
template<class Source>
inline void Place(Pcm& Mix,int Begin,int Length,double Pan,Source Sample)
{
    const int L=int(std::max(0.,Pan)*25.),R=int(std::max(0.,-Pan)*25.);
    const double Left=1.-.49*std::max(0.,Pan),Right=1.-.49*std::max(0.,-Pan);
    const int Count=std::min(Length*Ms,Frames-Begin*Ms-std::max(L,R));
    for (int N=0;N<Count;++N)
    {
        const int I=Begin*Ms+N;
        const double Value=Sample(N)*Soft(N,12)*Soft(Count-1-N,5*Ms);
        auto& A=Mix[2*(I+L)];
        auto& B=Mix[2*(I+R)+1];
        A=Add(A,Left*Value);
        B=Add(B,Right*Value);
    }
}

struct Air
{
    double Slow=0.,Fast=0.;
    double Band(double Input,double Lo,double Hi)
    {
        Slow+=Lo*(Input-Slow);
        Fast+=Hi*(Input-Fast);
        return Fast-Slow;
    }
};

// Гул за стеклом и дрожь поддона. Керамическая чашка касается блюдца дважды.
inline void Espresso(Pcm& Mix)
{
    Place(Mix,71,1910,-.76, [Pump=Air{},Hum=0.](int N) mutable
    {
        Hum+=Tau*49.83/Rate;
        const double Shake=Pump.Band(Noise(N+813),.021,.23);
        return Soft(N,94*Ms)*Soft(1910*Ms-N,137*Ms)*
            (310.*std::sin(Hum)+460.*std::sin(Hum*2.04)+1320.*Shake);
    });
    Place(Mix,318,1390,-.84,[Steam=Air{},Pressure=0.](int N) mutable
    {
        const double White=Noise(N+4218);
        Pressure+=.0019*(White-Pressure);
        return (2240.+6600.*Pressure)*Steam.Band(White,.31,.91)*
            Soft(N,49*Ms)*Soft(1390*Ms-N,460*Ms);
    });
    std::array<float,290*Ms> Cup{};
    using PosadkaEncore::Detail::Strike;
    for (int At:{0,52*Ms})
    {
        const double Strength=At ? .38:1.;
        Strike(Cup,At,1217,.031,Strength*2100.);
        Strike(Cup,At,2692,.057,Strength*1110.);
        Strike(Cup,At,3105,.038,Strength*1790.);
        Strike(Cup,At,441,.009,Strength*1570.);
    }
    Place(Mix,1977,290,-.68,[&](int N){return Cup[N];});
}

inline Pcm Street(const Impulses& Bank)
{
    Pcm Mix(Frames*2);
    // Шорох проезжающих слева направо шин, ветер и два независимых отражения.
    Air Road,Wind,Alley,Wall;
    for (int I=0;I<Frames;++I)
    {
        const double Gate=Soft(I,90*Ms)*Soft(Frames-I-1,228*Ms);
        const double Pan=Soft(I-660*Ms,3830*Ms);
        const double Near=Soft(I-720*Ms,1820*Ms)*Soft(5080*Ms-I,2390*Ms);
        const double Tyres=(920.+3150.*Near)*Road.Band(Noise(I+504811),.005,.102);
        const double Gust=2770.*Wind.Band(Noise(I+1045513),.006,.032);
        Mix[2*I]=Add(0,Gate*(Gust+(1.-.65*Pan)*Tyres+970.*Alley.Band(Noise(I+7),.01,.139)));
        Mix[2*I+1]=Add(0,Gate*(Gust+(.35+.65*Pan)*Tyres+1060.*Wall.Band(Noise(I+1630554),.014,.152)));
    }
    Espresso(Mix);
    Place(Mix,2400,85,-.15,[&](int N){return 3400.*Bank.Steel[N];});
    return Mix;
}

inline void Keys(Pcm& Mix,const Impulses& Bank,int Begin,bool Palm)
{
    // Дерево откликается низко, ладонь гасит второй отскок.
    std::array<float,153*Ms> Wood{};
    using PosadkaEncore::Detail::Strike;
    Strike(Wood,0,177,.022,3860.);
    Strike(Wood,0,382,.015,2120.);
    Strike(Wood,0,726,.007,1600.);
    const double Side=Palm ? .36:-.23;
    Place(Mix,Begin,153,Side,[&](int N){return (Palm ? .34:1.)*Wood[N];});
    const auto Clink=[&](int At,double Strength)
    {
        Place(Mix,Begin+At,85,Side+.11,[&](int N){return Strength*Bank.Steel[N];});
    };
    Clink(0,Palm ? 7020.:9650.);
    Clink(Palm ? 28:17,4360.);
    Clink(Palm ? 82:61,Palm ? 970.:3140.);
    if (!Palm) Clink(119,1740.);
}

inline void Receipt(Pcm& Mix,bool Paid)
{
    // Один длинный скользящий лист через окно или три пересчитанные купюры.
    const auto Leaf=[&](int At,int Length,int Seed,double Pan)
    {
        Place(Mix,At,Length,Pan,[Paper=Air{},Seed,Length,Fold=0.](int N) mutable
        {
            const double White=Noise(N+Seed);
            Fold+=.006*(White-Fold);
            const double Fray=1.+std::min(2.,19.*std::abs(Fold));
            return 1490.*Fray*Paper.Band(White,.19,.86)*Soft(N,19*Ms)*Soft(Length*Ms-N,67*Ms);
        });
    };
    if (Paid) Leaf(4100,396,907331,-.29);
    else
    {
        Leaf(4100,151,827713,.13);
        Leaf(4294,114,725330,.19);
        Leaf(4431,148,427319,.24);
    }
}

inline void Knock(Pcm& Mix,int At)
{
    // Те же два удара по крыше, по которым друзья узнают друг друга.
    const auto Answer=PosadkaChapters::RoofReply(false);
    for (int I=2*55*Ms;I<int(Answer.size());++I)
    {
        auto& Dest=Mix[(At-55)*Ms*2+I];
        Dest=Add(Dest,Answer[I]);
    }
}

inline void AfterCut(Pcm& Mix,const Impulses& Bank)
{
    // До щелчка двери слышна далёкая машина. Шаг частоты меняется
    // непрерывно, без скачка фазы на развороте сирены.
    Place(Mix,Cut,1680,.57,[Phase=0.,Haze=Air{}](int N) mutable
    {
        const double Hz=524.+288.*Soft(N,963*Ms)-174.*Soft(N-963*Ms,758*Ms);
        Phase+=Tau*Hz/Rate;
        const double Distant=Haze.Band(Noise(N+392218),.007,.087);
        return Soft(N,169*Ms)*Soft(1680*Ms-N,385*Ms)*
            (1170.*std::sin(Phase)+180.*std::sin(Phase*2)+1630.*Distant);
    });
    static const PosadkaEncore::Detail::Sounds Effects;
    Place(Mix,7730,350,-.23,[](int N){return 1.28*Effects.Door[N];});
    Place(Mix,7968,85,-.28,[&](int N){return 6080.*Bank.Latch[N];});
}
}

// 10 с, LR PCM16. Одинаковый фон первых 4,1 с позволяет заменить дубль
// при выборе, не прерывая уже звучащую очередь устройства.
inline std::vector<int16_t> Foley(bool Return,int Pick,bool Paid)
{
    using namespace WindowSound;
    static const Impulses Bank;
    // Один неизменяемый фон (1,92 МБ). При новом решении в кадре
    // не повторяем фильтрацию десяти секунд городского шума.
    static const Pcm Bed=Street(Bank);
    Pcm Mix=Bed;
    if (Return)
    {
        Receipt(Mix,Paid);
        Keys(Mix,Bank,4736,true);
        if (Pick==3) Knock(Mix,Cut);
        else
        {
            Place(Mix,Cut,85,.39,[&](int N){return 7170.*Bank.Latch[N];});
            Place(Mix,Cut+119,85,.42,[&](int N){return 4470.*Bank.Steel[N];});
        }
    }
    else
    {
        if (Pick==1) Keys(Mix,Bank,4100,false);
        else if (Pick==3) Knock(Mix,4100);
        else
        {
            // Клавиша на корпусе и короткое подтверждение конца записи.
            Place(Mix,4100,85,.28,[&](int N){return 2810.*Bank.Latch[N];});
            Place(Mix,4158,99,.28,[](int N)
            {
                return 3280.*std::sin(Tau*1047.*N/Rate)*Soft(N,4*Ms)*Soft(99*Ms-N,72*Ms);
            });
        }
        std::fill(Mix.begin()+2*Ms*Cut,Mix.end(),int16_t{});
        for (int I=(Cut-5)*Ms;I<Cut*Ms;++I)
        {
            const double Gain=Soft(Cut*Ms-1-I,5*Ms);
            Mix[2*I]=Add(0,Gain*Mix[2*I]);
            Mix[2*I+1]=Add(0,Gain*Mix[2*I+1]);
        }
        AfterCut(Mix,Bank);
    }
    return Mix;
}
}
