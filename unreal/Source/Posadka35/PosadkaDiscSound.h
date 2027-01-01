// №93. Кабинет Гоши после посадки. Стерео PCM16 LR 48 кГц, без реплик.
#pragma once
#include "PosadkaGraceSound.h"
#include "PosadkaReelSound.h"
#include "PosadkaTermsSound.h"

namespace PosadkaDisc::Foley
{
inline constexpr int TickMs=750,SlideMs=2400,StopMs=3000,ShotMs=1000,FallMs=ShotMs+650;
inline constexpr int SpanMs(int Id)
{
    switch (Id)
    {
    case 9:case 13:case 14:return 9000;
    case 10:case 12:case 15:return 6000;
    case 11:return PosadkaPenthouse::Chime::ScanMs;
    default:return 0;
    }
}

namespace Detail
{
using namespace PosadkaWharf::Foley::Detail;
using PosadkaBend::Foley::Detail::Strike;
using PosadkaTerms::Foley::Detail::Cloth;

// Из №85 возвращаются лифт и ветер за правым стеклом. При ожидании
// склеиваем хвост с разогнавшимся фоном, без провала раз в шесть секунд.
inline Pcm Room(int Id)
{
    const int Span=SpanMs(Id);
    if (!Span) return {};
    constexpr int Extra=431;
    auto Out=PosadkaGrace::Foley::Detail::Penthouse(Span+(Id==10 ? Extra:0),Id==15 ? 12:Id);
    if (Id==10)
    {
        for (int I=0;I<Extra*Ms;++I)
        {
            const double W=Soft(I-100*Ms,(Extra-220)*Ms);
            for (int Ch:{0,1})
            {
                const int J=2*(Span*Ms+I)+Ch;
                Out[J]=MixPcm(0,(1.-W)*Out[J]+W*Out[2*I+Ch]);
            }
        }
        Out.erase(Out.begin(),Out.begin()+Extra*Ms*2);
    }
    return Out;
}

// При смене направления маятника зуб попадает на одну из двух палет.
// У второй тише отскок, ниже частота звона. За ним отзывается корпус.
inline void Clock(Pcm& Out,double Gain)
{
    for (int At=TickMs/2;At<int(Out.size()/96);At+=TickMs)
    {
        const bool Back=(At/TickMs)%2!=0;
        Place(Out,At,93,.49,[=,Edge=Air{}](int I) mutable
        {
            const double T=double(I)/Rate;
            const double Tooth=Edge.Band(Noise(At*37+I),.21,.89);
            const double Tick=std::sin(Tau*(Back ? 2081.:2693.)*T);
            const double Wood=std::sin(Tau*491.*T)+.36*std::sin(Tau*1121.*T);
            return Gain*(Back ? .84:1.)*(2090.*Tooth*std::exp(-T*493.)+
                922.*Tick*std::exp(-T*218.)+433.*Wood*std::exp(-T*67.));
        });
        Strike(Out,At+(Back ? 14:9),.45,Back ? 718.:961.,Gain*(Back ? .038:.061),.006);
    }
}

// Сначала край корпуса срывается с полированного ореха. По мере
// движения вправо шероховатость металла модулирует низкий отклик стола.
// В конце ладонь глушит корпус, снизу под него заходит рука.
inline void Slide(Pcm& Out)
{
    Strike(Out,SlideMs,.06,192.,.29,.031);
    Strike(Out,SlideMs+8,.09,1761.,.11,.016);
    constexpr int Count=(StopMs-SlideMs)*Ms;
    Air Board,Metal,Grain;
    for (int I=0;I<Count;++I)
    {
        const double X=Soft(I,Count);
        const double Speed=Soft(I,117*Ms)*Soft(Count-I,193*Ms);
        const double Wood=Board.Band(Noise(72533-I),.004,.074);
        const double Edge=Metal.Band(Noise(92473+I),.073,.63);
        const double Rough=Grain.Band(Noise(23751+I),.0009,.0047);
        const double Rub=Speed*(.63+13.*std::abs(Rough))*(3350.*Wood+(661.+792.*Speed)*Edge);
        const int J=2*(SlideMs*Ms+I);
        Out[J]=MixPcm(Out[J],Rub*(.96-.23*X));
        Out[J+1]=MixPcm(Out[J+1],Rub);
    }
    Strike(Out,StopMs,.47,143.,.32,.027);
    Strike(Out,StopMs+19,.45,809.,.084,.011);
    Cloth(Out,3340,492,.38,.77);
}

// Одиночный выстрел за кадром. Ранние отражения в кабинете короче,
// чем у моста в №92. После падения на миг пропадает даже ход часов.
inline void Shot(Pcm& Out)
{
    using PosadkaTerms::Foley::Detail::Burst;
    for (int I=ShotMs*Ms;I<5100*Ms;++I)
    {
        const double Gain=1.-.968*Soft(I-ShotMs*Ms,39*Ms)*Soft(5100*Ms-I,2060*Ms);
        for (int Ch:{0,1}) Out[2*I+Ch]=MixPcm(0,Gain*Out[2*I+Ch]);
    }
    Burst(Out,ShotMs,-.67,.89,1.);
    Burst(Out,ShotMs+13,.79,.41,1.12);
    Burst(Out,ShotMs+36,-.27,.25,1.37);
    Burst(Out,ShotMs+89,.56,.13,1.66);
    Cloth(Out,ShotMs+392,456,.19,.57);
    Strike(Out,FallMs,.26,69.,.48,.061);
    Strike(Out,FallMs+43,.31,117.,.17,.043);
    Cloth(Out,FallMs+27,467,.31,.79);
}

// За дверью справа приближаются шаги. Полотно гасит высокие частоты,
// последние удары пяток слышны всё ближе к проёму.
inline void Hall(Pcm& Out)
{
    Pcm Steps(3000*96);
    for (int I=0;I<8;++I)
        PosadkaClash::Foley::Detail::Foot(Steps,42+367*I,.79-.026*I,
            (.35+.097*I)*(I%2 ? 1.:.88),true);
    double Door[2]{};
    for (int I=0;I<int(Steps.size());++I)
    {
        double& V=Door[I%2];
        V+=.087*(Steps[I]-V);
        const int J=6000*96+I;
        Out[J]=MixPcm(Out[J],V);
    }
}
}

inline std::vector<int16_t> Sound(int Id)
{
    using namespace Detail;
    if (Id==10)
    {
        static const auto Wait=[] {auto Loop=Room(10);Clock(Loop,1.);return Loop;}();
        return Wait;
    }
    auto Out=Room(Id);
    Clock(Out,Id==11 ? .24:.57);
    if (Id==9)
    {
        Cloth(Out,109,481,-.41,.68);
        Tap(Out,2860,.18,.18,134.);
        Cloth(Out,5850,351,.43,.51);
    }
    if (Id==11) PosadkaPenthouse::Chime::AddAt(Out,0,PosadkaPenthouse::Chime::Bell());
    if (Id==12 || Id==15)
    {
        if (Id==15)
        {
            // Утюг отвлекает Гошу. Один и тот же щелчок клавиши годится
            // и при наличии записи в протоколе, и после двух промахов.
            Tap(Out,362,-.46,.26,659.);
            Tap(Out,465,-.45,.13,1129.);
        }
        Cloth(Out,1962,421,.29,.64);
        Slide(Out);
    }
    if (Id==13 || Id==14)
    {
        if (Id==13) PosadkaReel::Foley::Detail::Patrol(Out);
        else Shot(Out);
        Hall(Out);
    }
    return Out;
}
}
