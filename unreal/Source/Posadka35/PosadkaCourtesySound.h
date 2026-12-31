// №55 «Вежливые люди». Фойе «Рубежа», только обстановка и действия, PCM16 LR 48 кГц.
#pragma once
#include "PosadkaCourtesyRun.h"
#include "PosadkaProofSound.h"
#include "PosadkaSoundcheckSound.h"

namespace PosadkaCourtesy::Foley
{
inline constexpr int DarkMs=500,SnapMs=680,FallMs=1230,StandMs=2550;
namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaProof::Foley::Detail::Shoes;
using PosadkaMarket::Foley::Detail::Tap;
using PosadkaSoundcheck::Foley::Detail::Click;
using PosadkaWard::Corridor::Fabric;

// Гул ламп и раздельные шумы со стороны дверей и лестницы.
// При отключении гаснет дроссель, вентилятор останавливается с выбегом.
inline Pcm Lobby(Phase P,int Span)
{
    Pcm Out(2*Ms*Span);
    const int Seed=int(P)*51413;
    Air Window,Downstairs,Fan;
    double Previous[2]{};
    for (int I=8*Ms;I<=(Span-10)*Ms;I+=6)
    {
        const double Fade=Soft(I-8*Ms,61*Ms)*Soft((Span-10)*Ms-I,135*Ms);
        const double Power=P==Phase::Entry ? 1.:P==Phase::Blackout ? Soft(DarkMs*Ms-I,334*Ms):0.;
        const double Spin=P==Phase::Entry ? 1.:P==Phase::Blackout ? Soft(1250*Ms-I,967*Ms):0.;
        const double Hum=Power ? Power*(314.*std::sin(Tau*99.9*I/Rate)+142.*std::sin(Tau*199.8*I/Rate)):0.;
        const double Motor=1150.*Spin*Fan.Band(Noise(I+Seed+7233),.013,.33);
        const double Road=1570.*Window.Band(Noise(I+Seed),.006,.104);
        const double Hall=871.*Downstairs.Band(Noise(I+Seed+1611),.043,.32);
        for (int K:{0,1})
        {
            const double Next=Fade*(K ? .39*Road+Hall+Motor+.83*Hum:Road+.34*Hall+.46*Motor+Hum);
            for (int J=0;J<6;++J) Out[2*(I+J)+K]=int16_t(Previous[K]+J*(Next-Previous[K])/6.);
            Previous[K]=Next;
        }
    }
    return Out;
}

// Один хлопок. Ранние отражения от стекла и лестничной клетки приходят
// из разных направлений. Энергия хвоста убывает к моменту падения.
inline void Report(Pcm& Out)
{
    constexpr int Span=532;
    static const auto Front=[]
    {
        std::array<float,Span*Ms> Burst{};
        Air Crack,Body,Stairs;
        double Angle=0.;
        for (int I=0;I<Span*Ms;++I)
        {
            const double White=Noise(I+11327);
            const double Fast=Crack.Band(White,.056,.97);
            const double Mid=Body.Band(White,.018,.15);
            const double Wash=Stairs.Band(Noise(52717+I),.011,.41);
            Angle+=Tau*(74.+125.*std::exp(-I/530.))/Rate;
            Burst[I]=float(13710.*Fast*std::exp(-I/345.)+
                (5950.*std::sin(Angle)+4370.*Mid)*std::exp(-I/1439.)+
                3320.*Wash*Soft(I,12*Ms)*std::exp(-I/6050.));
        }
        return Burst;
    }();
    const auto Wall=[&](int Delay,double Pan,double Gain)
    {
        Place(Out,SnapMs+Delay,Span,Pan,[=](int N){return Gain*Front[N];});
    };
    Wall(0,-.56,1.);
    Wall(17,.67,.33);
    Wall(41,-.23,.19);
    Wall(79,.36,.11);
}

// Удар подошвы, шорох рукава и ослабленный стук локтя о плитку.
// Связка ключей продолжает звенеть после остановки.
inline void Fall(Pcm& Out)
{
    Shoes(Out,FallMs-413,.19,.57);
    Fabric(Out,FallMs-342,560,.27,4300.);
    Tap(Out,FallMs-121,.28,.52,128.);
    Tap(Out,FallMs,.31,.89,81.);
    Click(Out,FallMs+100,.29,5170.);
    for (int Delay:{31,89,133})
        Place(Out,FallMs+Delay,85,.41,[=](int N)
        {
            return (Delay==31 ? 6740.:Delay==89 ? 3370.:1640.)*
                Impulses::At(PosadkaWard::Corridor::Material().Steel,N);
        });
}
}

inline std::vector<int16_t> Sound(const Take& V)
{
    using namespace Detail;
    if (!V.Audible()) return {};
    auto Out=Lobby(V.Now,V.DurationMs());
    switch (V.Now)
    {
    case Phase::Entry:
        Shoes(Out,120,-.79,.88);
        Shoes(Out,545,-.56,.73);
        Shoes(Out,1020,-.34,.52);
        Fabric(Out,2063,659,-.23,2340.);
        Click(Out,5337,.71,4190.);
        break;
    case Phase::Blackout:
        Click(Out,63,.72,5930.);
        Click(Out,331,-.48,3570.);
        Report(Out);
        Fall(Out);
        break;
    case Phase::Listen:
        Shoes(Out,250,.41,.74);
        Fabric(Out,541,825,.27,3980.);
        Tap(Out,998,.18,.49,146.);
        break;
    case Phase::Slip:
        Fabric(Out,23,516,.29,6140.);
        Shoes(Out,312,.28,.57);
        Tap(Out,445,.15,.62,114.);
        break;
    case Phase::Help:
        Fabric(Out,77,749,.11,4380.);
        Shoes(Out,840,.41,.46);
        Fabric(Out,1266,1203,.36,4910.);
        Shoes(Out,StandMs-494,.35,.73);
        Shoes(Out,StandMs,.18,.67);
        Click(Out,StandMs+77,.35,4730.);
        Fabric(Out,2610,400,.41,3990.);
        Fabric(Out,4630,574,-.34,2010.);
        break;
    case Phase::Leave:
        Fabric(Out,278,552,.29,3190.);
        for (int I=0;I<7;++I)
            Shoes(Out,520+I*364,.18-.146*I,.91-.106*I);
        Fabric(Out,4560,677,-.39,2380.);
        break;
    default:break;
    }
    return Out;
}
}
