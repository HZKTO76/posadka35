// Звук проходной, 48 кГц PCM16. Атмосфера и жесты, без актёрских голосов.
#pragma once
#include "PosadkaCafeFoley.h"

namespace PosadkaGate
{
namespace Outdoor
{
using namespace PosadkaCafe::WindowSound;

// Короткий толчок в ткани у груди и более сухой контакт двух кистей.
inline void Tap(Pcm& Sound,int Time,double Pan,bool Hands)
{
    Place(Sound,Time,190,Pan,[Hands,Tone=Air{},Time](int I) mutable
    {
        const auto V=Tone.Band(Noise(I+17*Time),.041,Hands ? .89:.32);
        const double Body=std::sin(I*Tau*(Hands ? 363.:127.)/Rate);
        return (Hands ? 7200.:6000.)*Body*std::exp(-I/(Hands ? 435.:1030.))+
            (Hands ? 11500.:5800.)*V*std::exp(-I/(Hands ? 224.:501.));
    });
}

inline Pcm YardTrack()
{
    static const Impulses Bank;
    Pcm Mix(Frames*2);
    // На остановке за забором отходит автобус. Вода капает с козырька справа.
    Place(Mix,0,10000,-.71,[Airflow=Air{},RPM=0.](int I) mutable
    {
        RPM+=Tau*(49.+23.*Soft(I-5720*Ms,1250*Ms))/Rate;
        const double Motor=260.*std::sin(RPM)+119.*std::sin(2.05*RPM);
        return Soft(I,95*Ms)*Soft(Frames-I,185*Ms)*
            (1440.*Airflow.Band(Noise(I),.0024,.044)+Motor*Soft(Frames-I,4300*Ms));
    });
    Place(Mix,0,10000,.83,[Drip=Air{}](int I) mutable
    {
        return Soft(I,75*Ms)*Soft(Frames-I,250*Ms)*380.*Drip.Band(Noise(I+481103),.15,.66);
    });
    for (int At:{463,1323,1920,3493,3724,5189,6030,6596,8065,9458})
        Place(Mix,At,108,.76,[](int I){return 763.*Impulses::At(Bank.Sheet,I);});
    Place(Mix,67,457,.54,[](int I)
    {
        return 8300.*Impulses::At(Bank.Latch,I)+5120.*Impulses::At(Bank.Sheet,I-89*Ms)+
               1720.*Impulses::At(Bank.Steel,I-156*Ms);
    });
    for (int At:{645,1645,2096,2449,4006,5000,7342,8560})
        Place(Mix,At,383,At>4000 ? -.45:.35,[Coat=Air{},At](int I) mutable
        {
            return Soft(I,109*Ms)*Soft(383*Ms-I,194*Ms)*1640.*Coat.Band(Noise(I+At*31),.092,.44);
        });
    Tap(Mix,2200,.34,false);
    Tap(Mix,2580,.34,false);
    Place(Mix,8700,390,.48,[](int I)
    {
        return 3660.*Impulses::At(Bank.Steel,I)+2410.*Impulses::At(Bank.Steel,I-82*Ms)
            +1270.*Impulses::At(Bank.Steel,I-135*Ms);
    });
    return Mix;
}
}
inline const auto& Ambience()
{
    static const auto Samples=Outdoor::YardTrack();
    return Samples;
}
inline const auto& Reply()
{
    static const auto Samples=[]
    {
        Outdoor::Pcm Track(2*5*Outdoor::Rate);
        Outdoor::Tap(Track,4640,.03,true);
        return Track;
    }();
    return Samples;
}
}
