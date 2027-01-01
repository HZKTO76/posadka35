// №93. Шестой исход. Два блока по три секунды, стерео PCM16 LR 48 кГц.
// У дальней пристани Утюг держится за настил. После выбора камера
// возвращается к Царёву в воде у моста. Без речи и музыки.
#pragma once
#include "PosadkaWaveSound.h"

namespace PosadkaShore::Foley
{
inline constexpr int BlockMs=3000,GripMs=1160,FirstMs=3360,SecondMs=3870,CutMs=4340;
inline constexpr int SpanMs(int Id){return Id>=38 && Id<=40 ? BlockMs:0;}

namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaWave::Foley::Detail::Splash;
inline constexpr double Hand=-.19;

// У причала ветер гуляет между сваями. Под настилом слышны отдельные
// всплески, а со стороны моста через реку доносится сирена. При смене
// плана возвращается знакомый мотор патруля и слышна вторая машина.
inline Pcm Water()
{
    constexpr int End=2*BlockMs*Ms;
    static_assert(PosadkaCross::Foley::SpanMs(19)==2*BlockMs);
    const auto Patrol=PosadkaCross::Foley::Sound(19);
    Pcm Out(2*End);
    Air Swell[2],Wind[2],Surface[2],Flow[2],Far;
    double Siren=0.,Echo=0.;
    for (int I=0;I<End;++I)
    {
        const double T=double(I)/Rate;
        const double Close=Soft(I-CutMs*Ms,53*Ms);
        Siren+=Tau*(825.+216.*std::sin(Tau*.467*T))/Rate;
        Echo+=Tau*(911.+147.*std::sin(Tau*.714*T+1.5))/Rate;
        const double Whine=Far.Band(std::sin(Siren)+.23*std::sin(2.*Siren),.003,.115);
        const double Alarm=(182.+64.*std::sin(Tau*.26*T))*Whine+
            Close*(465.*Whine+273.*std::sin(Echo));
        for (int Ch:{0,1})
        {
            const int N=I+Ch*146581;
            const double Surge=Swell[Ch].Band(Noise(419317-N),.00007,.00083);
            const double Gale=Wind[Ch].Band(Noise(N+73151),.0012,.067);
            const double Spray=Surface[Ch].Band(Noise(174813-N),.052,.54);
            const double Low=Flow[Ch].Band(Noise(93123+N),.0009,.016);
            const double Wave=(.67+28.*std::abs(Surge))*(2490.*Low+(346.+192.*Close)*Spray);
            const int J=2*I+Ch;
            Out[J]=Add(0,Wave+(951.-441.*Close)*Gale+Alarm*(Ch ? .67:1.)+
                (.053+.75*Close)*Patrol[J]);
        }
    }
    return Out;
}

// Мокрая ладонь скользит по кромке. Вода с рукава стекает между
// досками. От плеска остаются раздельные капли под настилом.
inline void Landing(Pcm& Out)
{
    Splash(Out,74,-.37,.72,false);
    Splash(Out,585,.34,.52,false);
    Splash(Out,GripMs+44,Hand,.32,false);
    Splash(Out,2140,.19,.18,false);
    Place(Out,GripMs,541,Hand,[Palm=Air{},Sleeve=Air{}](int I) mutable
    {
        const double Wet=Palm.Band(Noise(I+3745),.025,.58);
        const double Drag=Sleeve.Band(Noise(I-115164),.004,.1);
        const double Grip=Soft(I,91*Ms)*Soft(537*Ms-I,352*Ms);
        return Grip*(1980.*Wet+3860.*Drag);
    });
    PosadkaBend::Foley::Detail::Strike(Out,GripMs,Hand,106.,.32,.052);
    Splash(Out,CutMs+22,.26,.37,false);
    Splash(Out,CutMs+803,-.42,.23,false);
}

// Костяшки, пустота под доской и низкий отклик поперечины. Площадка
// напротив в 53 метрах, дальнее отражение возвращается через 309 мс.
inline void Knock(Pcm& Out,int At,double Force)
{
    Place(Out,At,287,0.,[=,Skin=Air{}](int I) mutable
    {
        const double T=double(I)/Rate;
        const double Tap=Skin.Band(Noise(At*173+I),.028,.71);
        const double Board=std::sin(Tau*179.*T)+.42*std::sin(Tau*417.*T);
        const double Beam=std::sin(Tau*94.*T);
        return Force*(6370.*Tap*std::exp(-T*311.)+4380.*Board*std::exp(-T*41.)+
            1680.*Beam*std::exp(-T*19.));
    });
    PosadkaBend::Foley::Detail::Strike(Out,At+309,-.68,144.,.066*Force,.026);
}

inline Pcm Bed()
{
    auto Out=Water();
    Landing(Out);
    // Отдельные очереди UE. Мягкие края одинаковы и при молчании,
    // и при стуке, фаза сирены не начинает новый цикл при выборе.
    constexpr int Block=BlockMs*Ms;
    for (int I=0;I<2*Block;++I)
    {
        const int J=I%Block;
        const double W=Soft(J-5*Ms,(I<Block ? 58:12)*Ms)*
            Soft(Block-J-5*Ms,(I<Block ? 12:218)*Ms);
        for (int Ch:{0,1}) Out[2*I+Ch]=Add(0,Out[2*I+Ch]*W);
    }
    return Out;
}
}

inline std::vector<int16_t> Sound(int Id)
{
    if (!SpanMs(Id)) return {};
    static const auto Common=Detail::Bed();
    const auto Start=Common.begin()+(Id==38 ? 0:BlockMs*2*Detail::Ms);
    Detail::Pcm Out(Start,Start+BlockMs*2*Detail::Ms);
    if (Id==40)
    {
        Detail::Knock(Out,FirstMs-BlockMs,.91);
        Detail::Knock(Out,SecondMs-BlockMs,.83);
    }
    return Out;
}
}
