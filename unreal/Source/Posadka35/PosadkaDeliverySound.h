// №35 «До первой получки». Храповик, стойки и три разных места выдачи.
// Стерео PCM16 LR 48 кГц. Отметки от начала фрагмента в миллисекундах.
#pragma once
#include "PosadkaCafeFoley.h"

namespace PosadkaDelivery::Foley
{
enum class Event { Load, Loose, Repair, Shop, Garage, Pickup };

inline constexpr int CueMs(Event Cue,int Index=0)
{
    if (Cue==Event::Load && (Index==0 || Index==1)) return (Index+1)*800;
    return Cue==Event::Repair && Index==0 ? 1000:-1;
}

namespace Detail
{
using namespace PosadkaCafe::WindowSound;

// Два слоя удара стойки. Верхний виток пружины отзывается на
// тряску чуть позже нижней чашки. Под картоном звон короче.
inline void Strut(Pcm& Out,int At,double Side,double Gain,bool Packed)
{
    Place(Out,At,278,Side,[=,Knock=Air{}](int N) mutable
    {
        const double T=double(N)/Rate;
        const double R=std::max(0.,T-.007);
        const double Cup=8040.*std::sin(Tau*T*117.)+2840.*std::sin(Tau*T*295.);
        const double Ring=4100.*std::sin(Tau*R*643.)+2140.*std::sin(Tau*R*1311.);
        return Gain*(Cup*std::exp(-T/.034)+Ring*std::exp(-R/(Packed ? .014:.071))+
            7580.*Knock.Band(Noise(N+At),.024,.62)*std::exp(-T/.008));
    });
}

inline void Pull(Pcm& Out,int At,int Span,double Side,double Gain)
{
    // Плоская лента идёт по ребру, скорость движения меняет частоту
    // трения волокон. При натяжении к концу движения ход короче.
    Place(Out,At,Span,Side,[=,Weave=Air{},Phase=0.](int N) mutable
    {
        const double Speed=Soft(N,Span*Ms/4)*Soft(Span*Ms-N,Span*Ms/2);
        Phase+=Tau*Speed*307./Rate;
        const double Thread=Weave.Band(Noise(N+37*At),.115,.81);
        return Gain*Speed*(2950.+1080.*std::sin(Phase))*Thread;
    });
}

inline void Ratchet(Pcm& Out,int At,double Side)
{
    // Удар зуба, возврат пружины, резонанс ручки. Началом сигнала
    // считается контакт в ближнем канале, до него есть короткая пауза.
    static const Impulses Stock;
    Place(Out,At,211,Side,[](int N)
    {
        return 10900.*Impulses::At(Stock.Latch,N)+5130.*Impulses::At(Stock.Steel,N-103)
            +4700.*Impulses::At(Stock.Sheet,N-1386)
            +4350.*std::sin(Tau*318.*N/Rate)*std::exp(-N/1210.);
    });
}

inline Pcm Secure(Event Cue)
{
    const bool Again=Cue==Event::Repair;
    Pcm Out(2*Ms*(Again ? 1600:2100));
    if (Again)
    {
        // Снять и заново пропустить ленту за чашкой.
        Strut(Out,29,.68,.54,false);
        Pull(Out,278,612,.52,1.13);
        Ratchet(Out,CueMs(Cue),.38);
        Pull(Out,1234,256,-.25,.56);
    }
    else
    {
        for (int I:{0,1})
        {
            const int At=CueMs(Cue,I);
            const double Side=I ? .57:-.54;
            Pull(Out,At-(I ? 537:739),I ? 423:642,Side,I ? .78:1.);
            Ratchet(Out,At,Side);
        }
        Strut(Out,1790,.12,.34,true);
    }
    return Out;
}

inline Pcm Slip()
{
    Pcm Out(2*Ms*1180);
    // Комплект съезжает в правую арку, отскакивает и оседает.
    Pull(Out,9,354,-.69,.95);
    Pull(Out,122,332,.37,.84);
    Strut(Out,350,.84,1.09,false);
    Strut(Out,414,.55,.66,false);
    Strut(Out,654,.28,.49,false);
    Strut(Out,838,.43,.27,false);
    return Out;
}

inline Pcm Thermal()
{
    Pcm Out(2*Ms*1800);
    // Три прохода шагового мотора разной длины, нож и отрыв чека.
    for (int At:{67,380,745})
    {
        const int Span=At==380 ? 318:246;
        Place(Out,At,Span,-.38,[=,Roll=Air{},Teeth=0.](int N) mutable
        {
            const double Drive=Soft(N,14*Ms)*Soft(Span*Ms-N,27*Ms);
            Teeth+=Tau*(326.+Drive*185.)/Rate;
            const double Feed=std::sin(Teeth)+.53*std::sin(Teeth*2.06);
            return Drive*(1910.*Feed+2510.*Roll.Band(Noise(N+At),.06,.53));
        });
    }
    static const Impulses Stock;
    Place(Out,1040,177,-.34,[](int N)
    {
        return 7360.*Impulses::At(Stock.Latch,N)+4470.*Impulses::At(Stock.Sheet,N-2748);
    });
    Place(Out,1260,443,.68,[Tear=Air{}](int N) mutable
    {
        const double Fray=Tear.Band(Noise(N+5764),.23,.89);
        return Soft(N,27*Ms)*Soft(443*Ms-N,217*Ms)*Fray*(2480.+920.*std::sin(N*.0023));
    });
    return Out;
}

inline Pcm Workshop()
{
    Pcm Out(2*Ms*2200);
    // Дребезжащая кнопка у ворот слева, ударный гайковёрт в боксе
    // справа, торцевая головка прокатывается по верстаку.
    Place(Out,37,635,-.75,[Coil=Air{}](int N) mutable
    {
        const double P=Tau*99.6*N/Rate;
        const double Rattle=std::max(0.,std::sin(P)-.31);
        return Soft(N,12*Ms)*Soft(635*Ms-N,145*Ms)*
            (1430.*std::sin(P)+3760.*Rattle*(std::sin(15.*P)+Coil.Band(Noise(N),.11,.67)));
    });
    static const Impulses Stock;
    for (int At:{746,856,941,1016,1081,1139})
    {
        Place(Out,At,108,.69,[At](int N)
        {
            const double Motor=3380.*std::sin(Tau*146.*N/Rate)*std::exp(-N/865.);
            return Motor+6630.*Impulses::At(Stock.Sheet,N)+1770.*Noise(At+N)*std::exp(-N/704.);
        });
    }
    for (int I=0;I<6;++I)
    {
        const int At=1420+128*I-6*I*I;
        // Целые сотые удерживают задержку правого уха на тех же отсчётах
        // при свёртке констант и при вычислении в цикле.
        Place(Out,At,116,(42-18*I)/100.,[I](int N)
        {
            return (7790.-1010.*I)*(Impulses::At(Stock.Steel,N)+.68*Impulses::At(Stock.Latch,N));
        });
    }
    return Out;
}

inline Pcm Spare()
{
    Pcm Out(2*Ms*2250);
    // Ребристый картон скользит по прилавку. Две упакованные
    // стойки поочерёдно ставят рядом и придерживают рукой.
    Place(Out,31,677,-.56,[Box=Air{}](int N) mutable
    {
        const double Drag=Soft(N,174*Ms)*Soft(677*Ms-N,116*Ms);
        return Drag*(5910.+1490.*std::sin(N*.016))*Box.Band(Noise(N+1873),.006,.159);
    });
    Strut(Out,618,-.43,.97,true);
    Pull(Out,788,471,.12,.69);
    Strut(Out,1180,.45,1.04,true);
    Strut(Out,1288,.37,.32,true);
    Pull(Out,1483,584,-.24,.74);
    return Out;
}
}

inline std::vector<int16_t> Sound(Event Cue)
{
    switch (Cue)
    {
    case Event::Load:case Event::Repair:return Detail::Secure(Cue);
    case Event::Loose:return Detail::Slip();
    case Event::Shop:return Detail::Thermal();
    case Event::Garage:return Detail::Workshop();
    case Event::Pickup:return Detail::Spare();
    default:return {};
    }
}
}
