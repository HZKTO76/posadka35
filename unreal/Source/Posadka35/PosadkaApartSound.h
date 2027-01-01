// №93. Разлад. Девять секунд после ответа, стерео PCM16 LR 48 кГц.
// 31–33 у входа в башню, 34–36 на мосту. Без реплик и музыки.
#pragma once
#include "PosadkaWaveSound.h"

namespace PosadkaApart::Foley
{
inline constexpr int ShotMs=4900,KneeMs=5700,ShoulderMs=5920;
inline constexpr int SpanMs(int Id){return Id>=31 && Id<=36 ? 9000:0;}

namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaTerms::Foley::Detail::Cloth;
using PosadkaBend::Foley::Detail::Strike;
using PosadkaClash::Foley::Detail::Foot;

// На тротуаре слышна петля стоящего патруля и реки. У входа
// проезжают машины, а справа под козырьком гудит вытяжка.
inline Pcm Outside(bool Bridge,bool Hit)
{
    static_assert(PosadkaCross::Foley::SpanMs(16)==SpanMs(31));
    auto Out=Bridge ? Pcm(SpanMs(34)*Ms*2):PosadkaCross::Foley::Detail::Outside(16);
    if (Bridge)
    {
        const auto Loop=PosadkaCross::Foley::Sound(19);
        for (int I=0;I<int(Out.size()/2);++I)
        {
            const double Fade=Soft(I-5*Ms,61*Ms)*Soft(int(Out.size()/2)-5*Ms-I,410*Ms);
            for (int Ch:{0,1}) Out[2*I+Ch]=Add(0,Fade*Loop[(2*I+Ch)%Loop.size()]);
        }
    }
    if (!Hit) return Out;
    // На мгновение после выстрела остаётся только низ мотора. Дорога
    // возвращается за спиной Утюга, когда он уже бежит в другую сторону.
    double Low[2]{};
    for (int I=ShotMs*Ms;I<int(Out.size()/2);++I)
    {
        const double Cut=Soft(I-ShotMs*Ms,28*Ms)*(1.-Soft(I-6380*Ms,1830*Ms));
        for (int Ch:{0,1})
        {
            auto& V=Out[2*I+Ch];
            Low[Ch]+=.038*(V-Low[Ch]);
            V=Add(0,V+Cut*(.21*Low[Ch]-V));
        }
    }
    return Out;
}

inline void Release(Pcm& Out,bool Bridge)
{
    // Те же касания диска, что в Stairs и Wave. На мосту отзывается
    // стойка ограждения. После склейки Царёв делает шаг к оцеплению.
    constexpr int Drop=PosadkaStairs::Foley::DiscMs;
    Cloth(Out,179,357,.31,.48);
    Strike(Out,Drop,.27,338.,.43,.036);
    Strike(Out,Drop+3,.27,1567.,.24,.018);
    Strike(Out,Drop+116,.29,513.,.27,.023);
    Strike(Out,Drop+132,.31,1173.,.13,.011);
    Strike(Out,Drop+153,.33,299.,.11,.012);
    if (Bridge) Strike(Out,Drop+28,.78,463.,.053,.078);
    Foot(Out,1620,.53,.89,true);
    Cloth(Out,2070,617,.36,.59);
}

// Царёв уходит вправо. Утюг, если тоже уходит, сначала разворачивается
// на месте тремя короткими переступаниями. Дальние шаги звучат тише.
inline void Leave(Pcm& Out,bool Bridge,bool Friend,bool Run)
{
    const int Start=Friend ? (Run ? 5620:4040):2710;
    const int Step=Friend ? (Run ? 360:540):470;
    if (Friend) Cloth(Out,Run ? 4950:3530,Run ? 554:834,-.38,Run ? .97:.65);
    for (int I=0;I<(Friend ? 10:14);++I)
    {
        const int At=Start+Step*I;
        const double Distance=Friend ? std::max(0,I-2)/7.:I/13.;
        const double Side=Friend ? -.39-.42*Distance:.35+.35*Distance;
        const double Near=Friend ? (I<3 ? .45:Run ? 1.03:.84):.93;
        const double Gain=Near*(I%2 ? .89:1.)*(1.-(Friend ? .48:.72)*Distance);
        Foot(Out,At,Side,Gain,Bridge);
        // Короткое отражение от каменного фасада. На мосту остаётся
        // гул настила и лёгкое дребезжание стойки у первой опоры.
        if (!Bridge) Foot(Out,At+31,-.57*Side,.16*Gain,false);
        else if (I==0) Strike(Out,At+28,.78,463.,.076*Gain,.078);
    }
}

inline void Cover(Pcm& Out,bool Bridge)
{
    for (int I=0;I<8;++I) Foot(Out,2560+320*I,.38+I*.034,I%2 ? .71:.89,Bridge);
    if (Bridge) PosadkaWave::Foley::Detail::Shot(Out,ShotMs,.61,KneeMs,ShoulderMs);
    else
    {
        PosadkaStairs::Foley::Detail::Report(Out,ShotMs);
        Cloth(Out,ShotMs+102,493,.57,.75);
        Strike(Out,KneeMs,.61,92.,.42,.053);
        Strike(Out,KneeMs+49,.61,141.,.19,.036);
        Cloth(Out,KneeMs,534,.61,.62);
        Strike(Out,ShoulderMs,.64,61.,.49,.076);
        Strike(Out,ShoulderMs+47,.64,119.,.16,.041);
        Cloth(Out,ShoulderMs,632,.64,.89);
    }
    Leave(Out,Bridge,true,true);
}
}

inline std::vector<int16_t> Sound(int Id)
{
    if (!SpanMs(Id)) return {};
    const bool Bridge=Id>=34,Hit=Id==32 || Id==35;
    auto Out=Detail::Outside(Bridge,Hit);
    Detail::Release(Out,Bridge);
    if (Hit) Detail::Cover(Out,Bridge);
    else
    {
        Detail::Leave(Out,Bridge,false,false);
        if (Id==33 || Id==36) Detail::Leave(Out,Bridge,true,false);
    }
    return Out;
}
}
