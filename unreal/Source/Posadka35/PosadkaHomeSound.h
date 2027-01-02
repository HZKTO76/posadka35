// №34. «Не глуши». Двор, ключи и старый мотор. PCM16 LR, 48 кГц.
#pragma once
#include "PosadkaHomeTiming.h"
#include "PosadkaMaster.h"
#include "PosadkaSmokeSound.h"
#include "PosadkaFamiliarSound.h"

namespace PosadkaHome::Foley
{
namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaWard::Corridor::Material;
using PosadkaWard::Corridor::Fabric;
using PosadkaStarlet::Foley::Detail::Click;
using PosadkaFamiliar::Foley::Detail::StrikeBody;

inline Pcm Yard()
{
    Pcm Out(2*2400*Ms);
    // Чужой двигатель скидывает обороты, отзывается дверца бардачка.
    Place(Out,11,1080,-.4,[Turn=0.,Exhaust=Air{}](int N) mutable
    {
        const double Spin=Soft(965*Ms-N,750*Ms);
        Turn+=Tau*(27.*Spin+18.*Soft(251*Ms-N,251*Ms))/Rate;
        const double Rough=Exhaust.Band(Noise(N+127),.006,.11);
        return Soft(N,71*Ms)*Soft(1040*Ms-N,351*Ms)*
            (1760.*std::sin(2.*Turn)+980.*std::sin(3.*Turn)+840.*std::sin(5.*Turn)+4520.*Rough);
    });
    StrikeBody(Out,735,.57,153.,.40,false);
    Click(Out,772,.53,3300.,Material().Latch);
    // Узнаваемый лязг калитки из №20. После первого стука петля ведёт.
    const auto Leaf=PosadkaSmoke::YardNoise::MetalGate();
    std::copy(Leaf.begin(),Leaf.end(),Out.begin()+2*Ms*1110);
    Place(Out,1212,885,.65,[Hinge=0.,Dust=Air{}](int N) mutable
    {
        const double Load=Soft(N,142*Ms)*Soft(885*Ms-N,372*Ms);
        const double Grind=Dust.Band(Noise(N+8111),.015,.148);
        Hinge+=Tau*(401.+308.*Load+213.*Grind)/Rate;
        return Load*(.81+.19*std::sin(.0027*N))*
            (2080.*std::sin(Hinge)+970.*std::sin(3.*Hinge)+2200.*Grind);
    });
    Click(Out,2130,.53,5430.,Material().Steel);
    return Out;
}

inline Pcm Exchange(bool Pair)
{
    Pcm Out(2*2100*Ms);
    // Справа брелок на ладони, слева ключи Данка падают на полку.
    Fabric(Out,31,481,.55,3050.);
    Click(Out,246,.59,4980.,Material().Steel);
    Keys(Out,Material(),563,true);
    Fabric(Out,910,586,-.42,3650.);
    if (Pair)
    {
        // На том же подоконнике ребята повторяют ответ из №32.
        // Два коротких от Царёва и третий с другой стороны через 480 мс.
        StrikeBody(Out,397,-.48,242.,.83,false);
        StrikeBody(Out,877,-.48,234.,1.,false);
        StrikeBody(Out,1357,.55,239.,1.,false);
    }
    else StrikeBody(Out,1357,-.48,162.,.48,false);
    Keys(Out,Material(),1433,false);
    Click(Out,1735,-.51,4280.,Material().Latch);
    return Out;
}

inline Pcm Radio(const PosadkaSound::Master* Song)
{
    Pcm Out(2*2600*Ms);
    const int At=CueMs(Event::Demo);
    if (Song && Song->Ready())
    {
        // В №29 этот дубль начинается с 10-й секунды окна OnTheBet.
        // Берём участок с 1,20 до 3,55 с дубля. Бас на 2,50 с попадает
        // на отметку 1,50 с сцены. Перед акцентом Царёв убирает громкость.
        constexpr int Start=200*Ms,Count=2350*Ms;
        Song->OnTheBet(Out.data()+Start*2,Count,11.2);
        for (int I=0;I<Count;++I)
        {
            const int ToCue=At*Ms-(Start+I);
            const double Pause=ToCue>0 ? Soft(ToCue-78*Ms,104*Ms):Soft(-ToCue,4*Ms);
            const double Gain=Soft(I,53*Ms)*Soft(Count-1-I,173*Ms)*Pause*.75;
            for (int J:{0,1})
            {
                auto& V=Out[2*(Start+I)+J];
                V=Add(0,V*Gain);
            }
        }
    }
    // Тактильный сигнал дублирует акцент даже без файла мастера.
    Click(Out,54,.25,6410.,Material().Latch);
    Fabric(Out,236,444,-.49,2680.);
    StrikeBody(Out,At,-.19,97.,1.62,false);
    Click(Out,At+14,.25,4540.,Material().Sheet);
    return Out;
}

inline Pcm Doorbell()
{
    Pcm Out(2*2300*Ms);
    const int At=CueMs(Event::Neighbor);
    Fabric(Out,52,492,.37,3490.);
    StrikeBody(Out,478,.32,181.,.86,false);
    Click(Out,911,.53,5050.,Material().Latch);
    // В подъезде слышен электромеханический звонок и короткая отдача.
    Click(Out,At,.1,7040.,Material().Steel);
    for (int Delay:{0,57})
    {
        Place(Out,At+Delay,883,Delay ? -.58:.36,[Delay](int N)
        {
            const double T=double(N)/Rate;
            const double Ring=std::sin(Tau*1233.*T)+.67*std::sin(Tau*1247.*T)+.38*std::sin(Tau*3172.*T);
            return (Delay ? 1370.:6220.)*std::exp(-T/.157)*Ring;
        });
    }
    return Out;
}

inline Pcm Recorder()
{
    Pcm Out(2*2500*Ms);
    const int At=CueMs(Event::Tape);
    // С того же двора в №20. Полоса диктофона, треск огня, обрыв
    // на касании кнопки. Отдельной аудиозаписи голоса свидетеля нет.
    Click(Out,43,-.33,5630.,Material().Latch);
    const auto Fire=PosadkaSmoke::YardNoise::Burn();
    Place(Out,97,1398,-.36,[&,Speaker=Air{}](int N) mutable
    {
        const double V=Speaker.Band(Fire[2*N]+Fire[2*N+1],.025,.46);
        return Soft(N,58*Ms)*(1.23*V+226.*Noise(N+8188));
    });
    Click(Out,1454,-.53,4160.,Material().Sheet);
    StrikeBody(Out,At,.22,213.,1.27,true);
    Click(Out,At,-.31,9140.,Material().Latch);
    Click(Out,At+83,-.31,4130.,Material().Steel);
    Fabric(Out,At+194,431,.56,2790.);
    return Out;
}

inline Pcm Stuck()
{
    Pcm Out(2*2000*Ms);
    for (int At:{21,389,659})
    {
        Click(Out,At,-.15,7760.,Material().Latch);
        Place(Out,At+22,193,.22,[At,Scrape=Air{}](int N) mutable
        {
            const double Teeth=std::max(0.,std::sin(Tau*N*(126.-N*.008)/Rate));
            return (330.+6160.*Teeth)*Scrape.Band(Noise(At+N),.048,.72)*std::exp(-N/3770.);
        });
    }
    StrikeBody(Out,1063,-.24,156.,.88,false);
    Fabric(Out,1273,518,-.38,2780.);
    return Out;
}

inline Pcm Ignition()
{
    Pcm Out(2*2700*Ms);
    const int At=CueMs(Event::Start);
    // В прологе первый такт холодного пуска через 1050 мс. Вместе
    // с полным ходом ключа возвращается знакомое звучание Читырки.
    const auto Cold=PosadkaCafe::Crank(false);
    std::copy(Cold.begin(),Cold.end(),Out.begin()+2*Ms*(At-1050));
    Keys(Out,Material(),53,true);
    Click(Out,At,.11,5820.,Material().Latch);
    Click(Out,At+106,-.18,3180.,Material().Steel);
    const auto Idle=PosadkaCafe::Running();
    for (int I=0;I<1300*Ms;++I)
    {
        const double Fade=Soft(I-474*Ms,363*Ms);
        for (int Ch:{0,1})
        {
            auto& V=Out[2*(At*Ms+I)+Ch];
            V=Add(0,(1.-Fade)*V+Fade*Idle[2*I+Ch]);
        }
    }
    return Out;
}

inline Pcm Landing()
{
    Pcm Out(2*2400*Ms);
    Place(Out,61,714,-.34,[Hum=Air{}](int N) mutable
    {
        const double P=Tau*99.8*N/Rate;
        return Soft(N,12*Ms)*Soft(714*Ms-N,19*Ms)*
            (1390.*std::sin(P)+720.*std::sin(3.*P)+3310.*Hum.Band(Noise(N+173),.02,.23));
    });
    Click(Out,771,-.47,7390.,Material().Latch);
    Click(Out,837,-.33,3960.,Material().Steel);
    Fabric(Out,854,624,.57,3260.);
    PosadkaWard::Corridor::Rubber(Out,1067,613,-.49,.74);
    StrikeBody(Out,1893,.31,101.,1.17,false);
    Click(Out,1921,.31,4190.,Material().Latch);
    return Out;
}
}

inline std::vector<int16_t> Sound(Event Cue,const PosadkaSound::Master* Song=nullptr,bool Pair=false)
{
    switch (Cue)
    {
    case Event::Arrival:return Detail::Yard();
    case Event::Keys:return Detail::Exchange(Pair);
    case Event::Demo:return Detail::Radio(Song);
    case Event::Neighbor:return Detail::Doorbell();
    case Event::Tape:return Detail::Recorder();
    case Event::Miss:return Detail::Stuck();
    case Event::Start:return Detail::Ignition();
    case Event::Sofa:return Detail::Landing();
    default:return {};
    }
}
}
