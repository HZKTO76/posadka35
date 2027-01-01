// №92. Конвой на повороте. Механические шумы, PCM16 LR 48 кГц.
#pragma once
#include "PosadkaCafeFoley.h"

namespace PosadkaBend::Foley
{
namespace Detail
{
using namespace PosadkaCafe::WindowSound;

// Короткий фронт контакта, упругая деформация и два резонанса металла.
// Второй резонанс затухает быстрее первого.
inline void Strike(Pcm& Out,int At,double Side,double Hz,double Level,double Decay)
{
    const int Span=std::min(int(Out.size()/96)-At-6,int(5200.*Decay));
    Place(Out,At,Span,Side,[=,Edge=Air{}](int I) mutable
    {
        const double T=double(I)/Rate;
        const double E=std::exp(-T/Decay);
        const double Body=std::sin(Tau*Hz*T)+.52*E*std::sin(Tau*Hz*2.74*T);
        const double Snap=Edge.Band(Noise(At*111+I),.03,.82);
        return Level*(6120.*E*Body+7100.*std::exp(-T*123.)*Snap);
    });
}

// При торможении обороты падают, шум шин и свист колодок приближаются.
inline Pcm Brakes()
{
    Pcm Out(1250*96);
    for (int Ch:{0,1})
    {
        const double Side=Ch ? .84:-.79;
        Place(Out,5,1238,Side,[=,Tyre=Air{},Disc=Air{},Motor=0.,Brake=0.](int I) mutable
        {
            const double Friction=Disc.Band(Noise(I-65301),.004,.16);
            const double Road=Tyre.Band(Noise(I+Ch*2177),.012,.36);
            const double Speed=1.-.69*Soft(I-289*Ms,895*Ms);
            Motor+=Tau*(47.+76.*Speed)/Rate;
            Brake+=Tau*(825.+513.*Speed+97.*Friction)/Rate;
            const double Approach=Soft(I,1050*Ms);
            const double Gain=(Ch ? .21+Approach:.72+.22*Approach)*Soft(I,108*Ms)*Soft(1238*Ms-I,128*Ms);
            const double Pad=Soft(I-367*Ms,284*Ms)*Soft(1210*Ms-I,151*Ms);
            return Gain*(876.*std::sin(Motor)+367.*std::sin(2.*Motor)+3540.*Road+
                Pad*(980.*std::sin(Brake)+2650.*Friction));
        });
    }
    return Out;
}

inline Pcm SideHit()
{
    Pcm Out(1100*96);
    Strike(Out,5,.71,69.,.93,.156);
    Strike(Out,31,.52,213.,.46,.082);
    Strike(Out,92,-.47,93.,.37,.143);
    // Кромка панели цепляет рёбра кузова. По мере замедления
    // между проходами по рёбрам проходит больше времени.
    Place(Out,43,998,.47,[Grain=Air{},Panel=Air{},Rib=0.,Scrape=0.](int I) mutable
    {
        const double Speed=1.-.84*Soft(I,998*Ms);
        const double Rough=Grain.Band(Noise(I+8381),.083,.64);
        const double Drag=Panel.Band(Noise(8292-I),.001,.074);
        Rib+=Tau*(7.+22.*Speed)/Rate;
        Scrape+=Tau*(421.+1142.*Speed+211.*Drag)/Rate;
        const double Bite=.37+.63*std::max(0.,std::sin(Rib));
        return Soft(I,9*Ms)*Soft(998*Ms-I,233*Ms)*Bite*
            (5900.*Rough+3640.*Drag+1130.*std::sin(Scrape));
    });
    return Out;
}

inline Pcm Latch(bool Held)
{
    Pcm Out((Held ? 450:650)*96);
    if (Held)
    {
        Strike(Out,5,-.39,1331.,.68,.047);
        Strike(Out,37,-.37,792.,.54,.062);
        Strike(Out,98,-.25,197.,.39,.058);
    }
    else
    {
        Place(Out,5,255,-.49,[Finger=Air{}](int I) mutable
        {
            return Soft(I,32*Ms)*Soft(255*Ms-I,88*Ms)*4750.*Finger.Band(Noise(I-6117),.05,.62);
        });
        Strike(Out,221,-.29,1331.,.46,.049);
        Strike(Out,317,.26,519.,.51,.054);
        Strike(Out,387,.32,471.,.19,.037);
    }
    return Out;
}

inline Pcm Door()
{
    Pcm Out(1200*96);
    Strike(Out,6,-.57,137.,.69,.094);
    Strike(Out,86,-.29,72.,.58,.122);
    for (int Ch:{0,1})
        Place(Out,84,1100,Ch ? .71:-.64,[=,Gust=Air{},Draught=Air{},Seal=Air{}](int I) mutable
        {
            const double White=Noise(I-9146*Ch);
            const double Low=Gust.Band(White,.001,.061);
            const double High=Draught.Band(White,.034,.41);
            const double Flow=Seal.Band(Noise(81017-I),.00017,.0028);
            const double Gap=Soft(I,Ch ? 329*Ms:143*Ms);
            return Gap*Soft(1100*Ms-I,171*Ms)*(.81+6.1*std::abs(Flow))*(4960.*Low+1510.*High);
        });
    Strike(Out,428,.62,106.,.47,.121);
    return Out;
}

inline Pcm Barrier()
{
    Pcm Out(1200*96);
    Strike(Out,6,-.73,149.,.96,.148);
    Strike(Out,24,-.63,681.,.47,.114);
    Strike(Out,125,-.38,243.,.68,.115);
    Strike(Out,291,.18,182.,.41,.084);
    // За последней стойкой остаётся тишина.
    return Out;
}
}

inline std::vector<int16_t> Sound(int Cue)
{
    switch (Cue)
    {
    case 1:return Detail::Brakes();
    case 2:return Detail::SideHit();
    case 3:return Detail::Latch(true);
    case 4:return Detail::Door();
    case 5:return Detail::Latch(false);
    case 6:return Detail::Barrier();
    default:return {};
    }
}
}
