// №93. Два года спустя. Утро у ворот, встреча и замки Читырки.
// 12 секунд стерео PCM16 LR 48 кГц, без речи и музыки.
#pragma once
#include "PosadkaCafeStart.h"
#include "PosadkaTermsSound.h"

namespace PosadkaTwoYears::Foley
{
inline constexpr int StartMs=400,StopMs=2000,TouchMs=7390,FirstMs=10220,SecondMs=10540;
inline constexpr int SpanMs(int Id){return Id==37 ? 12000:0;}

namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaTerms::Foley::Detail::Cloth;
using PosadkaBend::Foley::Detail::Strike;
using PosadkaClash::Foley::Detail::Foot;

// За оградой шуршат листья. Вдали по сухой дороге проезжает машина.
// Перед встречей шум шин уходит за стену, остаётся редкий щебет.
inline void Morning(Pcm& Out)
{
    Air Wind[2],Gust[2],Leaves[2],Tyres;
    for (int I=0;I<int(Out.size()/2);++I)
    {
        const double Fade=Soft(I-5*Ms,231*Ms)*Soft(int(Out.size()/2)-I-5*Ms,680*Ms);
        const double Pass=Soft(I-1060*Ms,2940*Ms)*Soft(6620*Ms-I,2210*Ms);
        const double Road=Pass*1280.*Tyres.Band(Noise(I-182431),.016,.19);
        const double Across=Soft(I-2460*Ms,3120*Ms);
        for (int Ch:{0,1})
        {
            const int N=I+Ch*498737;
            const double W=Wind[Ch].Band(Noise(N+27831),.0014,.035);
            const double H=Leaves[Ch].Band(Noise(514234-N),.047,.39);
            const double S=Gust[Ch].Band(Noise(N+713871),.00009,.00084);
            const double Airflow=(.73+27.*std::abs(S))*(1240.*W+220.*H);
            Out[2*I+Ch]=Add(0,Fade*(Airflow+Road*(Ch ? 1.-.67*Across:.33+.67*Across)));
        }
    }
    const auto Chirp=[&](int At,int Length,double Side,double Hz,double Level)
    {
        Place(Out,At,Length,Side,[=,Phase=0.,Rustle=Air{}](int I) mutable
        {
            const double T=double(I)/(Length*Ms);
            const double V=Rustle.Band(Noise(I+At*313),.021,.63);
            const double Pitch=Hz*(1.+.73*T-1.04*T*T+.032*std::sin(49.*T)+.018*V);
            Phase+=Tau*Pitch/Rate;
            const double Envelope=Soft(I,13*Ms)*Soft(Length*Ms-I,Length*Ms/2);
            return Level*Envelope*(std::sin(Phase)+.14*std::sin(2.07*Phase)+.48*V);
        });
    };
    Chirp(153,87,.81,3261.,398.);
    Chirp(276,54,.81,3470.,286.);
    Chirp(3410,99,-.78,2812.,525.);
    Chirp(3548,62,-.78,3163.,359.);
    Chirp(8810,104,.75,3218.,368.);
}

// Стальная задвижка, разгон полотна и стык направляющей. Два ролика
// возбуждают одну и ту же раму. Перед упором скорость падает, тон скрипа
// уходит вниз. Тяжёлый упор слышен дважды из-за отражения во дворе.
inline void Slide(Pcm& Out)
{
    using PosadkaCafe::IgnitionNoise::Resonance;
    Strike(Out,StartMs,-.28,187.,.62,.046);
    Strike(Out,StartMs+16,-.32,981.,.31,.025);
    Strike(Out,StartMs+73,-.29,103.,.45,.088);
    constexpr int Travel=StopMs-StartMs;
    Place(Out,StartMs,Travel,-.48,[Frame=Resonance(86.,.049),Rail=Resonance(241.,.023),
        Rasp=Air{},Phase=0.,Wheel=0.](int I) mutable
    {
        const double Speed=Soft(I-58*Ms,342*Ms)*Soft(Travel*Ms-I,258*Ms);
        Wheel+=Speed*5.7/Rate;
        const double Knurl=.75+.23*std::sin(Tau*Wheel)+.14*std::sin(Tau*Wheel*1.63);
        const double Grain=Noise(I-83897);
        const double Drag=Speed*Knurl*Grain;
        const double Rub=Rasp.Band(Drag,.023,.41);
        Phase+=Tau*(517.+162.*Speed+36.*Knurl+14.*Grain)/Rate;
        const double Squeak=Soft(I-1093*Ms,84*Ms)*Soft(Travel*Ms-I,288*Ms);
        return 43.*Frame.Step(Drag)+29.*Rail.Step(Drag)+1210.*Rub+
            Squeak*(420.+326.*Rub)*std::sin(Phase);
    });
    for (int At:{864,1292})
    {
        Strike(Out,At,-.54,137.,.31,.068);
        Strike(Out,At+13,-.56,628.,.12,.034);
    }
    Strike(Out,StopMs,-.68,73.,.73,.108);
    Strike(Out,StopMs+6,-.68,328.,.37,.075);
    Strike(Out,StopMs+44,.49,109.,.19,.069);
    Strike(Out,StopMs+83,-.65,697.,.13,.043);
}

inline void Meet(Pcm& Out)
{
    Cloth(Out,1600,585,-.65,.63);
    // Царёв выходит из проёма. Момент шага привязан к постановке стопы,
    // первая после переноса веса в 1,60 с. Утюг ждёт справа у машины.
    for (int I=0;I<8;++I)
    {
        const double Side=-.64+.064*I;
        const double Gain=(.66+.047*I)*(I%2 ? .91:1.);
        Foot(Out,2210+610*I,Side,Gain,false);
        Foot(Out,2244+610*I,-.53*Side,.15*Gain,false);
    }
    Cloth(Out,5150,624,.53,.48);
    Foot(Out,5760,.48,.52,false);
    Foot(Out,6370,.39,.45,false);

    // Рукава поднимаются с двух сторон. Один мягкий стук костяшек,
    // короткий шорох кожи, затем руки размыкаются.
    Cloth(Out,6550,792,-.31,.72);
    Cloth(Out,6601,734,.35,.65);
    Place(Out,TouchMs,145,.01,[Skin=Air{}](int I) mutable
    {
        const double T=double(I)/Rate;
        const double Rub=Skin.Band(Noise(I+597481),.015,.55);
        return 3980.*std::sin(Tau*(143.+84.*std::exp(-113.*T))*T)*std::exp(-T*74.)+
            Rub*(5770.*std::exp(-T*168.)+257.*Soft(I,19*Ms));
    });
    Cloth(Out,7530,715,-.27,.62);
    Cloth(Out,7604,624,.32,.47);
    Cloth(Out,8710,887,.46,.61);
}

// Place ограничен десятью секундами. Строим последние три секунды
// локально, чтобы не обрезать второй щелчок и последний шаг Утюга.
inline void Unlock(Pcm& Out)
{
    constexpr int Base=9000;
    Pcm Tail((SpanMs(37)-Base)*2*Ms);
    Foot(Tail,9440-Base,.43,.46,false);
    Foot(Tail,10050-Base,.46,.51,false);
    Foot(Tail,10660-Base,.52,.41,false);
    Cloth(Tail,9810-Base,736,.48,.57);

    // Две вспышки, у каждой свой ход реле на замыкание и на отпускание.
    // Тяги в дверях отпираются один раз, дальняя на долю секунды позже.
    for (int At:{FirstMs-Base,SecondMs-Base})
    {
        Strike(Tail,At,.65,791.,.36,.016);
        Strike(Tail,At+6,.64,1773.,.14,.009);
        Strike(Tail,At+139,.64,612.,.13,.012);
    }
    constexpr int Relay=FirstMs-Base;
    Place(Tail,Relay+9,123,.71,[Motor=Air{},Phase=0.](int I) mutable
    {
        const double V=Soft(I,16*Ms)*Soft(123*Ms-I,41*Ms);
        Phase+=Tau*(173.+146.*V+23.*Noise(I-9153))/Rate;
        return V*(1530.*Motor.Band(Noise(I+3753),.013,.39)+
            756.*std::sin(Phase)+420.*std::sin(Phase*3.11));
    });
    Strike(Tail,Relay+97,.71,164.,.52,.035);
    Strike(Tail,Relay+112,.41,178.,.31,.043);
    Strike(Tail,Relay+123,.47,547.,.19,.026);
    Cloth(Tail,10638-Base,812,.42,.44);
    for (std::size_t I=0;I<Tail.size();++I)
    {
        auto& V=Out[Base*2*Ms+I];
        V=Add(V,Tail[I]);
    }
}
}

inline std::vector<int16_t> Sound(int Id)
{
    if (!SpanMs(Id)) return {};
    Detail::Pcm Out(SpanMs(Id)*2*Detail::Ms);
    Detail::Morning(Out);
    Detail::Slide(Out);
    Detail::Meet(Out);
    Detail::Unlock(Out);
    return Out;
}
}
