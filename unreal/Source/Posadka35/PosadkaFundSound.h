// №59. Часы сцены в миллисекундах, стерео PCM16 LR 48 кГц.
// В паузах у стола и при выборе звуковая очередь не повторяется.
#pragma once
#include "PosadkaFundRun.h"
#include "PosadkaAdvanceSound.h"
#include "PosadkaWardSound.h"

namespace PosadkaFund::Foley
{
inline constexpr int BeatMs=2400;
namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaWard::Corridor::Fabric;
using PosadkaWard::Corridor::Material;
using PosadkaMarket::Foley::Detail::Tap;
using PosadkaMarket::Foley::Detail::Rustle;

// Кольцо ударяет о латунный ключ. При нажатии пальцем высокие
// частоты затухают быстрее, при отпускании остаётся хвост на столе.
inline void Key(Pcm& Out,int At,double Side,double Gain,bool Held)
{
    PosadkaCafe::WindowSound::Place(Out,At,213,Side,[=](int N)
    {
        const double T=double(N)/Rate,A=Tau*T;
        const double Rattle=4130.*std::sin(A*2681.)+2320.*std::sin(A*5129.);
        return Gain*(Rattle*std::exp(-T/(Held ? .011:.046))+
            4890.*Impulses::At(Material().Steel,N)+3180.*Impulses::At(Material().Latch,N-614));
    });
}

// Клавиша упирается в корпус. Колпачок сходит с упора при снятии пальца.
inline void Button(Pcm& Out,int At,bool Release)
{
    PosadkaCafe::WindowSound::Place(Out,At,92,.03,[=](int N)
    {
        const double T=double(N)/Rate;
        const double Click=std::sin(Tau*(Release ? 1317.:827.)*T);
        return (Release ? .62:1.)*(4370.*Click*std::exp(-T/.008)+5910.*Impulses::At(Material().Latch,N));
    });
}

inline void Pass(Pcm& Out,int Pick)
{
    // Вторая реплика. Ключ едет вместе с бумагой. Старт, трение,
    // затем слабый удар кольца при остановке и отпускание пальца.
    const double End=Pick==1 ? .70:.36;
    Key(Out,2320,.51,.43,true);
    PosadkaContract::Foley::Detail::Press(Out,BeatMs,.57);
    Rustle(Out,BeatMs,730,.51,.82);
    Rustle(Out,BeatMs+527,673,End,1.12);
    Key(Out,BeatMs+168,.50,.29,true);
    Key(Out,3594,End,.47,true);
    Key(Out,3680,End,.56,false);
}
}

inline std::vector<int16_t> Sound(const Take& V)
{
    using namespace Detail;
    using PosadkaAdvance::Foley::Detail::Garage;
    using Room=PosadkaAdvance::Phase;
    switch (V.Now)
    {
    case Phase::Entry:
    {
        auto Out=Garage(Room::Entry,3*BeatMs);
        Fabric(Out,103,721,-.45,3100.);
        Fabric(Out,2991,552,.46,3880.);
        Fabric(Out,5172,797,-.39,2620.);
        return Out;
    }
    case Phase::Inspect:
    {
        auto Out=Garage(Room::Inspect,2*BeatMs);
        if (V.Item==1)
        {
            Fabric(Out,329,478,.37,2480.);
            Tap(Out,700,-.57,.46,314.,true);
            Rustle(Out,835,615,-.49,.82);
            Rustle(Out,1474,391,-.56,.96);
        }
        else
        {
            Fabric(Out,473,421,-.42,2460.);
            Key(Out,820,.48,.61,true);
            Rustle(Out,1101,510,.51,.85);
            Key(Out,1640,.52,.59,false);
        }
        return Out;
    }
    case Phase::Answer:
    {
        auto Out=Garage(Room::Answer,3*BeatMs);
        Button(Out,680,false);
        Button(Out,950,true);
        Pass(Out,V.Pick);
        Fabric(Out,4758,791,.43,2860.);
        return Out;
    }
    case Phase::Review:
    {
        auto Out=Garage(Room::Review,2*BeatMs);
        Fabric(Out,623,491,-.35,3780.);
        Fabric(Out,1318,412,-.59,3230.);
        return Out;
    }
    default:return {};
    }
}
}
