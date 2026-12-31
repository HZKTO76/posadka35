// №69 «Без посадочного». От пассажирской двери до окна выдачи. Стерео PCM16 48 кГц.
#pragma once
#include "PosadkaAirliftRun.h"
#include "PosadkaOpenAirSound.h"
#include "PosadkaLetterSound.h"

namespace PosadkaAirlift::Foley
{
inline constexpr int BeatMs=int(Seconds*1000.+.5),StampMs=550;
static_assert(BeatMs==2400);
inline int SpanMs(const Take& V){return V.Now==Phase::Sweep ? 3000:V.Parts()*BeatMs;}

namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaMothersYard::Foley::Detail::Letter;
using PosadkaOpenAir::Foley::Detail::MixPcm;
using PosadkaOpenAir::Foley::Detail::Rustle;
using PosadkaOpenAir::Foley::Detail::Tap;

// Транспорт за окном слышен и на стоянке. Двигатель Читырки
// не дублируем, его оборотами управляет игрок.
// Дальний самолёт пересекает кадр. Шаг лопастей и шум струи меняются
// при проходе. За стеклом кассы остаётся только ветер. Фон на 12 кГц.
inline Pcm Bed(Phase P,int Span)
{
    const bool Cabin=P==Phase::Board || P==Phase::Ride;
    const int Seed=23717*int(P);
    Pcm Out(Span*Ms*2);
    Air Wind,Wake,Tyres;
    double Shaft=0.,LastL=0.,LastR=0.;
    for (int I=4*Ms;I<(Span-4)*Ms;I+=4)
    {
        const double Airflow=Wind.Band(Noise(I+Seed),.004,.12);
        const double Wash=Wake.Band(Noise(4711+Seed-I),.02,.34);
        double L=549.*Airflow,R=398.*Airflow+250.*Wash;
        if (Cabin)
        {
            // Соседняя машина уходит справа налево. Пассажирская дверь
            // при посадке закрывается в 4,32 с и приглушает улицу.
            const bool Park=P==Phase::Board;
            const double Across=Soft(I-1820*Ms,3980*Ms);
            const double Near=Park ? 0.:Soft(I-740*Ms,3420*Ms)*Soft(6480*Ms-I,2690*Ms);
            const double Road=(991.+3300.*Near)*Tyres.Band(Noise(81253+I),.015,.147);
            const double Street=Park ? 1.-.81*Soft(I-4300*Ms,62*Ms):.33;
            L+=Road*(.36+.64*Across)+540.*Airflow;
            R+=Road*(1.-.59*Across)+Wash*1370.*Street;
        }
        else if (P==Phase::Entry)
        {
            const double Across=Soft(I-650*Ms,7200*Ms);
            const double Near=Soft(I,3980*Ms)*Soft(Span*Ms-I,5390*Ms);
            Shaft+=4.*Tau*(91.-9.*Across)/Rate;
            const double Fan=Near*(914.*std::sin(Shaft)+344.*std::sin(2.*Shaft)+
                (1980.+944.*std::sin(.25*Shaft))*Airflow);
            L+=Fan*(1.-.67*Across);
            R+=Fan*(.33+.67*Across);
        }
        const double Fade=Soft(I-4*Ms,55*Ms)*Soft((Span-4)*Ms-I,95*Ms);
        L*=Fade;R*=Fade;
        for (int N=0;N<4;++N)
        {
            Out[2*(I+N)]=MixPcm(0,LastL+(L-LastL)*N*.25);
            Out[2*(I+N)+1]=MixPcm(0,LastR+(R-LastR)*N*.25);
        }
        LastL=L;LastR=R;
    }
    return Out;
}

inline void Board(Pcm& Out)
{
    // Рука тянет знакомую дверь Читырки. В звуке №12 защёлка через 140 мс.
    static const PosadkaEncore::Detail::Sounds Parts;
    Rustle(Out,3081,814,.79,.59);
    PosadkaCafe::WindowSound::Place(Out,4180,350,.91,[](int I){return 1.32*Parts.Door[I];});
    // Лента идёт через плечо к тоннелю. У замка слышен возврат язычка.
    PosadkaCafe::WindowSound::Place(Out,5590,870,.61,[Wheel=0.,Weave=Air{}](int I) mutable
    {
        const double Speed=Soft(I,295*Ms)*Soft(870*Ms-I,474*Ms);
        Wheel+=Tau*(111.+583.*Speed)/Rate;
        return Speed*(2330.*Weave.Band(Noise(I-713),.15,.73)+331.*std::sin(Wheel));
    });
    Tap(Out,6660,.35,.57,973.,true);
    Tap(Out,6707,.35,.29,281.);
}

inline void Road(Pcm& Out,bool Cup)
{
    // Кубок остался в машине только после второго исхода сходки.
    // Рация закрывает шумоподавитель, но не фильтрует собеседников.
    if (Cup)
    {
        Tap(Out,885,.68,.32,1687.,true);
        Tap(Out,1073,.71,.26,1883.,true);
    }
    PosadkaCafe::WindowSound::Place(Out,2400,750,.27,[Static=Air{},Crackle=Air{}](int I) mutable
    {
        const double Press=Soft(133*Ms-I,80*Ms)+Soft(I-593*Ms,51*Ms);
        const double Contact=std::abs(Crackle.Band(Noise(I+15331),.00037,.003));
        return (285.+3330.*Press+18840.*Contact)*Static.Band(Noise(I+755),.06,.45);
    });
    Tap(Out,3134,.27,.41,488.);
    Rustle(Out,2*BeatMs+253,407,.69,.49);
}

// Лампы переключает одно реле. Под нужной лампой пробойник
// опускается по центру окна. Чётко слышны пробивка и возврат пружины.
inline void PunchCue(Pcm& Out,int Code)
{
    for (int I=0;I<3;++I)
    {
        const double Pan=(I-1)*.61;
        Tap(Out,1000*I+8,Pan,.33,571.,true);
        if (I+1!=Code) continue;
        const int At=1000*I+500;
        Tap(Out,At,Pan,.84,173.);
        Tap(Out,At+67,Pan,.51,1027.,true);
    }
}

inline void PaperCue(Pcm& Out,bool Copy)
{
    if (Copy)
    {
        // Плоская резина, отклик стола и ограничитель штемпеля.
        static const auto Seal=[]{
            std::array<float,164*Ms> Hit{};
            using PosadkaEncore::Detail::Strike;
            Strike(Hit,0,114.,.028,6740.);
            Strike(Hit,31,261.,.016,2920.);
            Strike(Hit,5*Ms,1401.,.007,1770.);
            return Hit;
        }();
        PosadkaCafe::WindowSound::Place(Out,StampMs,164,-.17,[](int I){return Seal[I];});
        Tap(Out,StampMs+157,-.17,.32,861.,true);
        Letter(Out,1100,410,-.56,.93);
        Letter(Out,1320,490,.61,.81);
    }
    else
    {
        Letter(Out,1100,682,-.21,.68);
        Tap(Out,1810,.46,.58,92.);
        Tap(Out,1843,.46,.27,283.);
    }
}
}

inline std::vector<int16_t> Sound(const Take& V)
{
    using namespace Detail;
    const int Span=SpanMs(V);
    if (!Span) return {};
    auto Out=Bed(V.Now,Span);
    switch (V.Now)
    {
    case Phase::Board:Board(Out);break;
    case Phase::Ride:Road(Out,V.Code==2);break;
    case Phase::Entry:
        Tap(Out,220,.49,.48,163.);
        Letter(Out,2*BeatMs+406,730,-.24,.64);
        break;
    case Phase::Sweep:PunchCue(Out,V.Code);break;
    case Phase::Miss:
        Tap(Out,78,.12,.47,261.);
        Letter(Out,195,510,-.26,.38);
        break;
    case Phase::Proof:PaperCue(Out,V.Copy);break;
    case Phase::Answer:
        if (V.Copy) Letter(Out,357,731,V.Pick==1 ? .34:-.57,.61);
        else Rustle(Out,338,538,V.Pick==1 ? -.46:.68,.56);
        Tap(Out,3*BeatMs+129,.23,.43,272.);
        break;
    default:break;
    }
    return Out;
}
}
