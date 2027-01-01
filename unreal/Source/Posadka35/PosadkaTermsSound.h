// №92. Открытый воздух, шаги на обочине и два исхода разговора.
// Только шумовая дорожка, PCM16 LR 48 кГц. Реплики добавляет TermsLines.
#pragma once
#include "PosadkaClashSound.h"
#include "PosadkaBendSound.h"

namespace PosadkaTerms::Foley
{
namespace Detail
{
using namespace PosadkaCafe::WindowSound;
inline constexpr int Duration=7000;

// Воздух у отбойника. Несовпадающие порывы в двух ушах, общий низкий
// фон срезается к концу плана. Длинный хвост отделяет сцену от журнала.
inline Pcm Verge(int Cue)
{
    Pcm Out(Duration*Ms*2);
    for (int Side:{-1,1})
        Place(Out,7,6982,.94*Side,[Stream=Air{},Grass=Air{},Wind=Air{},Side,Cue](int I) mutable
        {
            const double Gust=Wind.Band(Noise(I+77133*Side+297931*Cue),.000043,.00046);
            const double W=Stream.Band(Noise(I+19903*Side),.0016,.036);
            const double H=Grass.Band(Noise(I+831718*Cue-15737*Side),.069,.37);
            const double Rise=Soft(I,139*Ms)*Soft(6982*Ms-I,736*Ms);
            const double Hush=Cue==3 ? 1.-.79*Soft(I-1251*Ms,31*Ms)*Soft(5870*Ms-I,3640*Ms):1.;
            return Rise*Hush*(.73+34.*std::abs(Gust))*(842.*W+129.*H);
        });
    return Out;
}

inline void Cloth(Pcm& Out,int At,int Length,double Pan,double Level)
{
    Place(Out,At,Length,Pan,[=,Folds=Air{},Edge=Air{},Fibre=Air{}](int I) mutable
    {
        const double Low=Folds.Band(Noise(At*907+I),.012,.094);
        const double Dust=Edge.Band(Noise(At*43-I),.082,.67);
        const double Grain=Fibre.Band(Noise(61631+I+At),.00028,.0036);
        const double Fade=Soft(I,Length*Ms/4)*Soft(Length*Ms-I,Length*Ms*2/3);
        return Level*Fade*(.61+17.*std::abs(Grain))*(2430.*Low+1130.*Dust);
    });
}

inline Pcm Walk()
{
    Pcm Out=Verge(1);
    using PosadkaBend::Foley::Detail::Strike;
    // Щелчок замка и короткий полый отклик захлопнувшейся двери.
    Strike(Out,26,-.57,714.,.34,.041);
    Strike(Out,92,-.54,83.,.72,.096);
    Strike(Out,123,-.57,198.,.24,.078);
    const auto Steps=[&](int Delay,int Span,int Count,double Side,double Level)
    {
        for (int I=1;I<=Count;++I)
        {
            const int At=Delay+(Span*I+Count/2)/Count;
            const double Pan=Side*(1.-.39*I/Count)+(I%2 ? -.061:.061);
            const double Weight=Level*(I==Count ? .79:I%2 ? .91:1.);
            PosadkaClash::Foley::Detail::Foot(Out,At,Pan,Weight,false);
        }
    };
    Steps(470,4300,9,.27,.64);
    Steps(830,5340,12,.77,.58);
    Steps(0,6280,14,-.81,.49);
    Cloth(Out,4750,698,.31,1.32);
    return Out;
}

inline Pcm Agreement()
{
    Pcm Out=Verge(2);
    // Рука опускается. Ответное движение куртки и поворот носка на месте.
    Cloth(Out,141,859,.26,.87);
    Cloth(Out,926,972,-.37,.69);
    Place(Out,1591,347,-.22,[Grain=Air{},Crust=Air{}](int I) mutable
    {
        const double Grit=Grain.Band(Noise(I+35691),.041,.54);
        const double Twist=Crust.Band(Noise(I-6842),.004,.081);
        return Soft(I,51*Ms)*Soft(347*Ms-I,198*Ms)*(839.*Grit+1767.*Twist);
    });
    Cloth(Out,3450,491,.61,.41);
    return Out;
}

// Короткий фронт, низкий хлопок и отражения от борта и открытой насыпи.
// С ростом задержки из эха быстрее уходят высокие частоты.
inline void Burst(Pcm& Out,int At,double Side,double Scale,double Spread)
{
    Place(Out,At,int(410.*Spread),Side,[=,Front=Air{},Body=Air{},Tail=Air{}](int I) mutable
    {
        const double T=I/(Spread*Rate);
        const double Crack=Front.Band(Noise(I+7312),.035,.89/Spread);
        const double Pressure=Body.Band(Noise(I+612813),.003,.092/Spread);
        const double Field=Tail.Band(Noise(613129-I),.002,.037/Spread);
        const double Low=std::sin(Tau*(78.+29.*std::exp(-67.*T))*T);
        return Scale*(16400.*std::exp(-T*353.)*Crack+
            std::exp(-T*52.)*(7240.*Low+15310.*Pressure)+7720.*std::exp(-T*11.)*Field);
    });
}

inline Pcm Aftermath()
{
    Pcm Out=Verge(3);
    Burst(Out,1250,.14,1.,1.);
    Burst(Out,1266,-.74,.38,1.32);
    Burst(Out,1307,.84,.26,1.56);
    Burst(Out,1436,-.68,.18,2.04);
    Burst(Out,1662,.56,.097,2.72);
    // Опора коленом, затем плечом. При падении ладонь и ткань задевают
    // крупный песок. Вторая посадка левее и глуше первой.
    PosadkaClash::Foley::Detail::Foot(Out,1790,-.36,.83,false);
    Cloth(Out,1831,514,-.49,.69);
    PosadkaBend::Foley::Detail::Strike(Out,2380,-.59,63.,.42,.081);
    Cloth(Out,2380,719,-.61,.96);
    Cloth(Out,2828,388,-.56,.31);
    return Out;
}
}
inline std::vector<int16_t> Sound(int Cue)
{
    switch (Cue)
    {
    case 1:return Detail::Walk();
    case 2:return Detail::Agreement();
    case 3:return Detail::Aftermath();
    default:return {};
    }
}
}
