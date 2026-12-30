// №30, «На бис». Прямая запись из №29, её отражения и шумы «Дилайтс».
// Стерео PCM16 LR 48 кГц, без новых музыкальных источников.
#pragma once
#include "PosadkaStepsSound.h"
#include "PosadkaRowSound.h"

namespace PosadkaDelights::Foley
{
enum class Event { Doors,Case,Count,Clean,Duet,Take,Give,Keep,Solo,Bell,Miss };

namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaWard::Corridor::Fabric;
using PosadkaWard::Corridor::Material;
using PosadkaStarlet::Foley::Detail::Click;
using PosadkaDawn::Foley::Detail::Fold;
using PosadkaSteps::Foley::Detail::Sole;
using PosadkaRow::Venue::Hands;

// Тихий шум вентилятора под сценой и движение людей в двух рядах.
inline void Hall(Pcm& Out,int Begin,int Span)
{
    for (int C=0;C<2;++C)
    {
        Air Floor,Coats;
        for (int I=0;I<Span*Ms;++I)
        {
            const double Vent=Floor.Band(Noise(14386+I+C*392813),.005,.068);
            const double Row=Coats.Band(Noise(77328+I+C*65377),.042,.23);
            const double Fade=Soft(I,119*Ms)*Soft(Span*Ms-1-I,171*Ms);
            const double Murmur=.73+.4*Noise(I/(211*Ms)+C*31);
            auto& V=Out[2*(I+Begin*Ms)+C];
            V=Add(V,Fade*(1050.*Vent+530.*Murmur*Row));
        }
    }
}

inline void Thud(Pcm& Out,int At,double Side,double Level)
{
    Place(Out,At,242,Side,[=,Body=Air{}](int N) mutable
    {
        const double T=double(N)/Rate;
        return Level*(5220.*Body.Band(Noise(N+At),.014,.21)*std::exp(-T/.023)+
            (5820.*std::sin(Tau*117.*T)+3290.*std::sin(Tau*189.*T))*std::exp(-T/.039));
    });
}

inline Pcm Entrance()
{
    Pcm Out(2400*2*Ms);
    // У входа льёт. Когда тяжёлая дверь закрывается, верхние частоты
    // пропадают почти сразу, низкий шум двора остаётся за стеклом.
    for (int C=0;C<2;++C)
    {
        Air Rain,Pane;
        for (int I=0;I<2230*Ms;++I)
        {
            const double Airflow=Noise(I+C*120057);
            const double Open=Soft(1440*Ms-I,470*Ms);
            const double Level=Soft(I,43*Ms)*Soft(2230*Ms-1-I,530*Ms);
            Out[2*I+C]=Add(0,Level*(2350.*Open*Rain.Band(Airflow,.16,.92)+
                1890.*Pane.Band(Airflow,.012,.094)));
        }
    }
    for (int At:{51,133,172,229,399,430,589,657,916})
        Click(Out,At,.61*Noise(At),1600.,Material().Steel);
    Click(Out,254,.71,4800.,Material().Latch);
    Sole(Out,497,true,-.57,.81);
    Sole(Out,1048,false,.26,.68);
    Thud(Out,1330,-.68,1.13);
    Click(Out,1377,-.68,5230.,Material().Sheet);
    Hall(Out,1160,1240);
    Fabric(Out,1529,650,.59,2160.);
    return Out;
}

inline Pcm Till()
{
    Pcm Out(1740*2*Ms);
    Hall(Out,0,1740);
    for (int At:{67,215,330}) Click(Out,At,.71,3880.,Material().Latch);
    Click(Out,420,.64,5640.,Material().Sheet);
    Place(Out,435,488,.54,[Run=Air{}](int N) mutable
    {
        const double T=double(N)/Rate;
        return Soft(N,16*Ms)*Soft(488*Ms-N,32*Ms)*
            (3570.*Run.Band(Noise(N+314),.016,.31)+710.*std::sin(Tau*T*(163.-109.*T)));
    });
    Thud(Out,897,.45,.76);
    for (int At:{923,941,992,1037,1200,1382})
        Click(Out,At,.51+.25*Noise(At),4260.,Material().Steel);
    Fold(Out,1347,328,.26,.77);
    return Out;
}

inline Pcm Stage(Event Cue,const PosadkaSound::Master* Song,unsigned Late)
{
    using E=PosadkaSteps::Foley::Event;
    const auto Tape=Cue==Event::Count ? E::Voice:Cue==Event::Clean ? E::Clean:E::Duet;
    auto Out=PosadkaSteps::Foley::Sound(Tape,Song,Late);
    // Прямой сигнал без сдвига, скорости и питча. С конца, чтобы отражения
    // от дальней стены и балкона брались с исходной записи, без обратной связи.
    const int Frames=int(Out.size()/2);
    for (int I=Frames-1;I>=19*Ms;--I)
    {
        const double Fade=Soft(Frames-1-I,133*Ms);
        for (int C=0;C<2;++C)
        {
            const int Near=I-(C ? 19:27)*Ms,Far=I-(C ? 73:61)*Ms;
            const double Early=Near>=0 ? .152*Out[2*Near+1-C]:0.;
            const double LateWall=Far>=0 ? .076*Out[2*Far+C]:0.;
            auto& V=Out[2*I+C];
            V=Add(V,Fade*(Early+LateWall));
        }
    }
    Hall(Out,0,6000);
    Fabric(Out,1264,259,.87,1240.);
    Fabric(Out,3477,322,-.83,1410.);
    Hands(Out,5290,534,16,.17,1350.);
    return Out;
}

inline Pcm Envelope()
{
    Pcm Out(1380*2*Ms);
    Hall(Out,0,1380);
    Fold(Out,71,215,-.68,1.17);
    // Угол конверта скребёт по лаку, летит к правой руке.
    for (int I=0;I<6;++I)
    {
        const double Pan=-.67+.27*I;
        Place(Out,245+116*I,217,Pan,[=,Edge=Air{}](int N) mutable
        {
            return Soft(N,94*Ms)*Soft(217*Ms-N,110*Ms)*Edge.Band(Noise(N+I*23091),.057,.42)*
                (4120.-374.*I);
        });
    }
    Fold(Out,997,264,.71,1.09);
    Click(Out,1034,.62,1580.,Material().Sheet);
    return Out;
}

inline Pcm Result(Event Cue)
{
    Pcm Out(3000*2*Ms);
    Hall(Out,0,3000);
    if (Cue==Event::Keep)
    {
        Fold(Out,106,294,-.53,1.1);
        Fabric(Out,318,786,-.6,4180.);
        Click(Out,865,-.58,4700.,Material().Latch);
        Sole(Out,1320,true,-.58,.81);
        Sole(Out,1951,false,-.24,.54);
        Sole(Out,2524,true,-.12,.33);
    }
    else
    {
        // Купюры пересчитаны вручную. После соло зарплату отдаёт Вики.
        const bool Solo=Cue==Event::Solo;
        const double Side=Solo ? .59:-.48;
        for (int At:{146,357,526,688}) Fold(Out,At,143,Side,1.04);
        Thud(Out,933,Side,.59);
        Fold(Out,1140,499,-Side,1.23);
        Fabric(Out,1572,627,-Side,2670.);
        if (Solo)
        {
            Hands(Out,81,925,29,-.36,1470.);
            Hands(Out,934,1850,109,.32,1920.);
            Hands(Out,1771,1060,58,-.46,1740.);
        }
        else Click(Out,2140,-Side,2160.,Material().Steel);
    }
    return Out;
}

inline Pcm Outcome(bool Caught)
{
    const int Length=Caught ? 860:1630;
    Pcm Out(Length*2*Ms);
    Hall(Out,0,Length);
    if (Caught)
    {
        PosadkaStarlet::Foley::Detail::Cast(Out,true);
        Fold(Out,496,271,.43,.64);
    }
    else
    {
        Sole(Out,36,false,.43,.87);
        Place(Out,124,418,.51,[Shoe=Air{}](int N) mutable
        {
            const double T=double(N)/Rate;
            return Soft(N,23*Ms)*Soft(418*Ms-N,179*Ms)*
                (5210.*Shoe.Band(Noise(N+3105),.036,.64)+1770.*std::sin(Tau*T*(835.-317.*T)));
        });
        Thud(Out,463,-.27,1.18);
        Fabric(Out,516,566,-.44,3370.);
        PosadkaSteps::Foley::Detail::Breath(Out,878,640,-.25,1.02);
    }
    return Out;
}
}

inline std::vector<int16_t> Sound(Event Cue,const PosadkaSound::Master* Song=nullptr,unsigned Late=0)
{
    switch (Cue)
    {
    case Event::Doors:return Detail::Entrance();
    case Event::Case:return Detail::Till();
    case Event::Count:case Event::Clean:case Event::Duet:return Detail::Stage(Cue,Song,Late);
    case Event::Take:return Detail::Envelope();
    case Event::Give:case Event::Keep:case Event::Solo:return Detail::Result(Cue);
    case Event::Bell:case Event::Miss:return Detail::Outcome(Cue==Event::Bell);
    default:return {};
    }
}
}
