// №93. Читырка сходит с подъёмника. Стерео PCM16 LR 48 кГц, без речи и музыки.
#pragma once
#include "PosadkaBendSound.h"
#include "PosadkaCafeStart.h"

namespace PosadkaLegacy::Foley
{
using PosadkaCafe::WindowSound::Pcm;
inline constexpr int LatchMs=180,UtugMs=301,TsarevMs=311;
inline constexpr int LiftMs=1640,TyresMs=3780,StopMs=4120;
inline constexpr int FirstMs=4720,SecondMs=5040;
inline constexpr int SpanMs(int Id){return Id==52 ? 6000:0;}

namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaBend::Foley::Detail::Strike;
using PosadkaCafe::IgnitionNoise::Resonance;

// Защёлка за кадром. Каждый ключ бьёт о своё кольцо на разворотах
// маятника Keys::Angle. Ушко и перо звенят с разным затуханием.
inline void Ring(Pcm& Out)
{
    Strike(Out,LatchMs,-.86,228.,.63,.034);
    Strike(Out,LatchMs+11,-.83,1123.,.38,.029);
    Strike(Out,LatchMs+53,-.81,417.,.27,.042);
    const auto Clink=[&](int At,double Side,double Pitch,double Gain)
    {
        std::array<float,316*Ms> Pair{};
        using PosadkaEncore::Detail::Strike;
        Strike(Pair,0,2361.*Pitch,.056,2240.);
        Strike(Pair,0,3877.*Pitch,.046,2020.);
        Strike(Pair,0,7411.*Pitch,.013,1310.);
        Strike(Pair,47,1151.*Pitch,.026,880.);
        Strike(Pair,47,2973.*Pitch,.071,1690.);
        Strike(Pair,47,5269.*Pitch,.041,1210.);
        Place(Out,At,int(Pair.size())/Ms,Side,[&](int I)
        {
            return Gain*(Pair[I]+1410.*Soft(3*Ms-I,3*Ms)*Noise(I+At*17));
        });
    };
    // У Утюга короче подвес. С каждым взмахом расхождение растёт.
    double Strength=1.;
    for (int K=0;K<5;++K)
    {
        Clink(UtugMs+256*K,.36,1.116,.69*Strength);
        Clink(TsarevMs+277*K,-.44,1.,Strength);
        Strength*=-.62;
    }
    Clink(TsarevMs+31,-.42,1.,-.47);
}

// Открывается клапан. Пока машина висит на лапах, слышны поток
// масла и вибрации обеих стоек. С уходом нагрузки падает давление.
inline void Lower(Pcm& Out)
{
    Strike(Out,LiftMs,.72,508.,.44,.022);
    constexpr int Travel=TyresMs-LiftMs;
    Place(Out,LiftMs,StopMs-LiftMs,.65,[Flow=Air{},Drift=Air{},Valve=0.](int I) mutable
    {
        const double Load=Soft(I,147*Ms)*Soft(Travel*Ms-I,193*Ms);
        const double Jet=Soft(I,24*Ms)*Soft((StopMs-LiftMs)*Ms-I,225*Ms);
        const double Ripple=Drift.Band(Noise(I-548351),.00013,.0018);
        const double Hiss=Flow.Band(Noise(I+69473),.029,.46);
        Valve+=Tau*(432.+289.*Load+836.*Ripple+58.*Hiss)/Rate;
        return Jet*(.28+.72*Load)*(2130.*Hiss+(315.+286.*Hiss)*std::sin(Valve));
    });
    for (int Ch:{0,1})
    {
        Place(Out,LiftMs,Travel,Ch ? .48:-.57,[Ch,Post=Resonance(89.+7.*Ch,.046),
            Roller=Resonance(213.+17.*Ch,.019),Rail=Air{}](int I) mutable
        {
            const double Speed=Soft(I-14*Ms,186*Ms)*Soft(Travel*Ms-I,138*Ms);
            const double Rasp=Speed*Noise(I+Ch*532373);
            const double Seam=Rail.Band(Rasp,.0002,.0028);
            return (1.+17.*std::abs(Seam))*(31.*Post.Step(Rasp)+21.*Roller.Step(Rasp));
        });
    }
}

// Пятно контакта расплющивается, подвеска выбирает остаток хода.
// Через 340 мс внизу встаёт на упор уже свободная каретка.
inline void Settle(Pcm& Out)
{
    Place(Out,TyresMs,402,.08,[Rubber=Air{},Phase=0.](int I) mutable
    {
        const double T=double(I)/Rate;
        Phase+=Tau*(61.+68.*std::exp(-51.*T))/Rate;
        const double Body=5700.*std::sin(Phase)*std::exp(-16.*T);
        const double Scuff=Rubber.Band(Noise(I+18439),.013,.19);
        return Soft(I,2*Ms)*(Body+6280.*Scuff*std::exp(-29.*T));
    });
    Strike(Out,TyresMs+25,-.41,107.,.42,.059);
    Strike(Out,TyresMs+174,.34,82.,.25,.044);
    Strike(Out,StopMs,.53,137.,.56,.063);
    Strike(Out,StopMs+15,-.48,189.,.32,.041);
    Strike(Out,StopMs+59,.51,891.,.16,.023);
}

// Как у проходной, реле щёлкает на обеих вспышках, а тяги двигаются
// только один раз. Через обшивку дальней двери слышен второй упор.
inline void Locks(Pcm& Out)
{
    for (int At:{FirstMs,SecondMs})
    {
        Strike(Out,At,.32,791.,.48,.016);
        Strike(Out,At+6,.33,1773.,.17,.009);
        Strike(Out,At+139,.32,612.,.13,.012);
    }
    Place(Out,FirstMs+8,116,.28,[Drive=Air{},Shaft=0.](int I) mutable
    {
        const double Speed=Soft(I,17*Ms)*Soft(116*Ms-I,41*Ms);
        Shaft+=Tau*(158.+184.*Speed+44.*Noise(I+8153))/Rate;
        return Speed*(931.*std::sin(Shaft)+570.*std::sin(3.13*Shaft)+
            1780.*Drive.Band(Noise(I+48317),.018,.37));
    });
    Strike(Out,FirstMs+97,.29,162.,.54,.034);
    Strike(Out,FirstMs+114,-.13,191.,.34,.038);
}

// Два пути отражения от стен бокса. Каждое последующее отражение
// тише и глуше. В хвосте остаются только вентиляция и сквозняк у ворот.
inline void Workshop(Pcm& Out)
{
    const int Count=int(Out.size()/2);
    double Wall[2]{};
    for (int I=44*Ms;I<Count;++I)
        for (int Ch:{0,1})
        {
            const double Near=Out[2*(I-637-Ch*201)+1-Ch];
            const double Far=Out[2*(I-2053+Ch*332)+Ch];
            Wall[Ch]+=.46*(.26*Near+.17*Far-Wall[Ch]);
            auto& Sample=Out[2*I+Ch];
            Sample=Add(Sample,Wall[Ch]);
        }
    Air Vent,Door[2];
    for (int I=0;I<Count;++I)
    {
        const double Fade=Soft(I-5*Ms,83*Ms)*Soft(Count-I-5*Ms,314*Ms);
        const double Fan=68.*std::sin(Tau*99.8*I/Rate)+526.*Vent.Band(Noise(I+9317),.014,.174);
        for (int Ch:{0,1})
        {
            const double Draft=1140.*Door[Ch].Band(Noise(46271-I-Ch*610391),.002,.036);
            auto& Sample=Out[2*I+Ch];
            Sample=Add(0,Fade*(Sample+Draft+(Ch ? .64:1.)*Fan));
        }
    }
}
}

inline Pcm Sound(int Id)
{
    if (!SpanMs(Id)) return {};
    Pcm Out(SpanMs(Id)*2*Detail::Ms);
    Detail::Ring(Out);
    Detail::Lower(Out);
    Detail::Settle(Out);
    Detail::Locks(Out);
    Detail::Workshop(Out);
    return Out;
}
}
