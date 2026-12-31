// №50 «Рубеж». Кафе у окна, стерео PCM16 48 кГц без музыки и речи.
#pragma once
#include "PosadkaWindowRun.h"
#include "PosadkaOpenAirSound.h"

namespace PosadkaWindow::Foley
{
inline constexpr int SlideMs=int(Take::Travel*1000.);

namespace Detail
{
namespace Cafe=PosadkaCafe::WindowSound;
using Cafe::Air;
using Cafe::Ms;
using Cafe::Rate;
using Cafe::Pcm;
using Cafe::Noise;
using Cafe::Soft;
using Cafe::Tau;
using Cafe::Impulses;
using PosadkaOpenAir::Foley::Detail::MixPcm;
using PosadkaMothersYard::Foley::Detail::Letter;
using PosadkaEncore::Detail::Strike;

// За стеклом шины одной машины проходят слева направо. У стойки
// остаются шум холодильника и далёкие голоса за перегородкой.
inline Pcm Ambience(Phase P,int Span)
{
    Pcm Out(2*Ms*Span);
    Air Tyres,Motor,RoomTone,Gust;
    const int Seed=int(P)*13247;
    const int Centre=(Span/3+Seed%(Span/2))*Ms;
    double LastL=0.,LastR=0.;
    for (int N=8*Ms;N<(Span-8)*Ms;N+=6)
    {
        const double Car=Soft(1579*Ms-std::abs(N-Centre),1483*Ms);
        const double Pan=Soft(N-Centre+991*Ms,1982*Ms);
        const double Road=(697.+2431.*Car)*Tyres.Band(Noise(Seed+N),.013,.17);
        const double Cool=892.*Motor.Band(Noise(Seed-227-N),.011,.24);
        const double Flow=Gust.Band(Noise(Seed+4517-N),.00021,.0017);
        const double Guests=(590.+16350.*std::abs(Flow))*RoomTone.Band(Noise(Seed+517+N),.049,.41);
        const double Gate=Soft(N-8*Ms,75*Ms)*Soft((Span-8)*Ms-N,144*Ms);
        const double Left=Gate*(Road*(1.-.64*Pan)+Guests+.37*Cool);
        const double Right=Gate*(Road*(.36+.64*Pan)+.43*Guests+Cool);
        for (int I=0;I<6;++I)
        {
            const int J=2*(N+I);
            Out[J]=MixPcm(0,LastL+(Left-LastL)*I/6.);
            Out[J+1]=MixPcm(0,LastR+(Right-LastR)*I/6.);
        }
        LastL=Left;LastR=Right;
    }
    return Out;
}

inline const Impulses& Stock()
{
    static const Impulses Bank;
    return Bank;
}

inline void Click(Pcm& Out,int At,double Side,double Gain,bool Light=false)
{
    Cafe::Place(Out,At,85,Side,[=](int N)
    {
        const auto& Bank=Stock();
        const double Hit=Impulses::At(Light ? Bank.Steel:Bank.Latch,N);
        return Gain*(7260.*Hit+3910.*Impulses::At(Bank.Sheet,N-521));
    });
}

// Вибрация телефона передаётся через полую стойку стола.
// Короткий дребезг кнопок слышен только во время разгона.
inline void Buzz(Pcm& Out,int At,double Side)
{
    Cafe::Place(Out,At,327,Side,[Turn=0.,Rub=Air{}](int N) mutable
    {
        const double Power=Soft(N,43*Ms)*Soft(327*Ms-N,91*Ms);
        Turn+=Tau*(83.+69.*Power)/Rate;
        const double Rattle=Rub.Band(Noise(731+N),.05,.35);
        return Power*(2120.*std::sin(Turn)+850.*std::sin(2.*Turn)+
            4180.*Rattle*Soft(94*Ms-N,55*Ms));
    });
    Click(Out,At+397,Side,.48);
}

inline void Saucer(Pcm& Out,int At,double Side)
{
    static const auto Ring=[](){
        std::array<float,201*Ms> Wave{};
        Strike(Wave,0,403.,.017,2570.);
        Strike(Wave,0,1493.,.053,2120.);
        Strike(Wave,0,2771.,.034,3210.);
        Strike(Wave,34*Ms,2771.,.021,1340.);
        return Wave;
    }();
    Cafe::Place(Out,At,201,Side,[](int N){return Ring[N];});
    Click(Out,At+77,Side+.08,.32,true);
}

// Сначала край сдвигается с места, в конце цепляется за следующую
// строку. Тембр и панорама меняются с положением рамки.
inline Pcm Slide(int Row)
{
    if (Row<0 || Row>3) return {};
    Pcm Out(2*Ms*SlideMs);
    const double Side=.21-.14*Row;
    Click(Out,1,Side,.47);
    Cafe::Place(Out,4,133,Side,[=,Grip=Air{},Edge=Air{}](int N) mutable
    {
        const double Speed=Soft(N,16*Ms)*Soft(133*Ms-N,51*Ms);
        const double Grain=Noise(17315+Row*12241+N);
        return Speed*(3240.*Grip.Band(Grain,.033,.21)+
            (2110.+290.*Row)*Edge.Band(Grain,.29,.88));
    });
    Cafe::Place(Out,112,43,Side,[=](int N)
    {
        return (4350.+231.*Row)*Impulses::At(Stock().Sheet,N);
    });
    return Out;
}
}

inline std::vector<int16_t> Sound(const Take& V)
{
    using namespace Detail;
    switch (V.Now)
    {
    case Phase::Entry:
    {
        auto Out=Ambience(V.Now,8000);
        Cafe::Espresso(Out);
        Buzz(Out,16,.34);
        Click(Out,2336,.31,.68);
        Letter(Out,2864,583,-.23,.48);
        if (V.Deal==2) Click(Out,3932,-.31,.51);
        else
        {
            Letter(Out,3770,639,.18,.66);
            if (V.Deal==3) Letter(Out,4212,365,-.27,.59);
        }
        Saucer(Out,5532,.62);
        Click(Out,7429,.37,.44,true);
        return Out;
    }
    case Phase::Ticket:
    {
        auto Out=Ambience(V.Now,4000);
        Letter(Out,118,682,-.23,.88);
        Click(Out,1077,-.15,.64);
        Click(Out,1268,-.13,.33);
        Letter(Out,2081,458,.25,.58);
        Click(Out,3122,.22,.57,true);
        return Out;
    }
    case Phase::Scan:return Slide(V.Row);
    case Phase::Wrong:
    {
        auto Out=Ambience(V.Now,4000);
        Click(Out,67,.17,.74);
        Letter(Out,380,589,-.18,.76);
        Saucer(Out,1467,.52);
        Click(Out,2714,.42,.49);
        Letter(Out,3081,614,.18,.49);
        return Out;
    }
    case Phase::Proof:
    {
        auto Out=Ambience(V.Now,8000);
        Click(Out,65,.16,.74,true);
        Letter(Out,236,559,-.17,.66);
        Saucer(Out,1472,.57);
        if (V.Assisted) Click(Out,2470,.32,.43);
        Letter(Out,3714,778,-.36,.57);
        Click(Out,4713,-.23,.43);
        Click(Out,4883,-.24,.32);
        Letter(Out,6671,747,.21,.71);
        return Out;
    }
    case Phase::Answer:
    {
        auto Out=Ambience(V.Now,8000);
        if (V.Pick==1) Letter(Out,61,647,-.13,.69);
        else if (V.Pick==2) Click(Out,279,.26,.41,true);
        else
        {
            Letter(Out,53,428,.24,.75);
            Letter(Out,312,731,-.37,.62);
        }
        Click(Out,2057,.31,.34);
        Saucer(Out,3479,.54);
        Letter(Out,5251,579,V.Pick==2 ? .33:-.21,.47);
        Click(Out,6917,.31,.42);
        return Out;
    }
    case Phase::Review:
    {
        auto Out=Ambience(V.Now,4000);
        Click(Out,1983,.38,.47);
        if (V.Stamped) Letter(Out,416,589,.04,.38);
        Saucer(Out,1611,.58);
        Letter(Out,2328,759,-.33,.62);
        Click(Out,3429,V.Pick==2 ? .44:-.24,.66,true);
        return Out;
    }
    default:return {};
    }
}
}
