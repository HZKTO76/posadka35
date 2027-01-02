// №51 «Доля за работу». Радиорубка ДК, PCM16 LR 48 кГц.
// Один и тот же участок каждой дорожки доступен отдельно и в контрольной записи.
#pragma once
#include "PosadkaStudioRun.h"
#include "PosadkaOpenAirSound.h"

namespace PosadkaStudio::Foley
{
inline constexpr int StartMs=440,SoloEndMs=1960,MixEndMs=3960,SignalMs=2000;
inline constexpr double ConcertIn=3.2; // Та же метка r02, что на проверке в №48.

namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaOpenAir::Foley::Detail::MixPcm;
using PosadkaMothersYard::Foley::Detail::Letter;
using PosadkaProof::Foley::Detail::Microphone;
using PosadkaMarket::Foley::Detail::Tap;
namespace Garage=PosadkaSpare::Foley;

// Вытяжка у двери слева и гул питания пульта справа. Низкочастотный
// фон считаем на 8 кГц, сигналы, механика и звук каналов остаются на 48.
inline Pcm Booth(Phase P,int Span)
{
    Pcm Out(2*Ms*Span);
    Air Vent,Rack;
    const int Seed=int(P)*73487;
    double Left=0.,Right=0.;
    for (int N=8*Ms;N<(Span-8)*Ms;N+=6)
    {
        const double Ramp=Soft(N-8*Ms,74*Ms)*Soft((Span-8)*Ms-N,112*Ms);
        const double Fan=1220.*Vent.Band(Noise(Seed+N),.016,.19);
        const double Power=103.*std::sin(Tau*100.*N/Rate)+547.*Rack.Band(Noise(Seed-N),.11,.53);
        const double L=Ramp*(Fan+.37*Power),R=Ramp*(Power+.52*Fan);
        for (int I=0;I<6;++I)
        {
            Out[(N+I)*2]=MixPcm(0,Left+(L-Left)*I/6.);
            Out[(N+I)*2+1]=MixPcm(0,Right+(R-Right)*I/6.);
        }
        Left=L;Right=R;
    }
    return Out;
}

// Ход движка слышен с его стороны. На обратном пути палец отпускает
// рукоятку чуть раньше упора. Время движения задаёт Take::Fader.
inline void Slider(Pcm& Out,bool Friend,int BackMs)
{
    const double Side=Friend ? .48:-.48;
    for (int At:{400,BackMs})
    {
        PosadkaCafe::WindowSound::Place(Out,At,550,Side,[=,Track=Air{},Dust=Air{}](int N) mutable
        {
            const double X=double(N)/(550*Ms);
            const double Speed=4.*X*(1.-X);
            const double Friction=Track.Band(Noise(431*At+N+int(Friend)*8311),.11,.54);
            const double Load=Dust.Band(Noise(177*At-N),.0007,.0087);
            return Speed*(1750.+14370.*Load)*Friction;
        });
        Tap(Out,At+541,Side,At==400 ? .34:.48,237.);
    }
}

// Из №45 берём только створку и воспроизведение с телефона. Без
// сохранённого пятака в паузе слышна связка и второй щелчок замка.
inline Pcm YardTape(bool Coin)
{
    Pcm Tape(2*Ms*(MixEndMs-StartMs)),Source(2*Ms*4000);
    Garage::Detail::Gate(Source,false);
    std::copy_n(Source.begin()+2050*2*Ms,1360*2*Ms,Tape.begin()+171*2*Ms);
    if (Coin)
    {
        std::fill(Source.begin(),Source.end(),0);
        Garage::Detail::Replay(Source);
        constexpr int First=Garage::CueMs(Garage::Event::Listen);
        for (int I=0;I<2450*2*Ms;++I)
        {
            auto& S=Tape[924*2*Ms+I];
            S=MixPcm(S,Source[First*2*Ms+I]);
        }
    }
    else
    {
        Garage::Detail::Key(Tape,942,.29,.89,true);
        Garage::Detail::Key(Tape,1808,.37,.68,true);
        Garage::Detail::Clunk(Tape,2417,.58,.82,true);
        Garage::Detail::Clunk(Tape,2871,.58,.83);
    }
    return Tape;
}

inline const Pcm& Yard(bool Coin)
{
    if (Coin)
    {
        static const auto Tape=YardTape(true);
        return Tape;
    }
    static const auto Keys=YardTape(false);
    return Keys;
}

// Тот же вход и огибающая в одиночном и совместном прослушивании.
// Участок с концерта читается только из проверенного мастера. При его
// отсутствии механика пульта и второй канал продолжают работать.
inline void Monitor(Pcm& Out,const Take& V,const PosadkaSound::Master* Master)
{
    const bool Both=V.Now==Phase::Mix;
    const int End=Both ? MixEndMs:SoloEndMs;
    const int FramesToPlay=(End-StartMs)*Ms;
    const auto* Field=(Both || V.Friend) ? &Yard(V.Coin):nullptr;
    Pcm Song;
    if ((Both || !V.Friend) && Master && Master->Ready())
    {
        Song.resize(2*FramesToPlay);
        Master->OnTheBet(Song.data(),FramesToPlay,ConcertIn);
    }
    if (Song.empty() && !Field) return;
    Take At=V;
    for (int I=0;I<FramesToPlay;++I)
    {
        At.T=(I+StartMs*Ms)/double(Rate);
        const double Gain=At.Fader(V.Friend)*Soft(I,11*Ms)*Soft(FramesToPlay-I,52*Ms);
        for (int Ch:{0,1})
        {
            const int Index=I*2+Ch;
            auto& S=Out[StartMs*2*Ms+Index];
            if (Field) S=MixPcm(S,Gain*.84*(*Field)[Index]);
            if (!Song.empty()) S=MixPcm(S,Gain*.76*Song[Index]);
        }
    }
}

// Реле контрольной лампы и короткий студийный сигнал на отметке E.
// Перед ним микрофон закрывается. До нажатия в очередь идёт только Cue.
inline void Signal(Pcm& Out)
{
    for (int N=(SignalMs-81)*Ms;N<(SignalMs+174)*Ms;++N)
    {
        const double Gate=Soft((SignalMs-26)*Ms-N,55*Ms)+Soft(N-(SignalMs+110)*Ms,64*Ms);
        for (int Ch:{0,1}) Out[N*2+Ch]=MixPcm(0,Gate*Out[N*2+Ch]);
    }
    Tap(Out,SignalMs,-.12,.71,157.,true);
    PosadkaCafe::WindowSound::Place(Out,SignalMs,102,0.,[](int N)
    {
        return 5610.*std::sin(Tau*1000.*N/Rate)*Soft(N,2*Ms)*Soft(102*Ms-N,36*Ms);
    });
}
}

// Шорох рукавов, хват за чашку, люфт скобы, мягкая посадка на пульт.
// Нулевая метка совпадает с началом жеста. Стороны заданы по парному плану.
inline std::vector<int16_t> Transfer(bool FromFriend)
{
    using namespace Detail;
    Pcm Out(2*Ms*int(Take::TransferLength*1000.+.5));
    const double From=FromFriend ? -.52:.52;
    const auto Brush=[&](int At,int Span,double Side,double Gain)
    {
        PosadkaCafe::WindowSound::Place(Out,At,Span,Side,[=,Cloth=Air{},Rub=Air{}](int N) mutable
        {
            const double U=double(N)/(Ms*Span);
            const double Pressure=std::sin(.5*Tau*U);
            const double Fibers=Cloth.Band(Noise(N+At*613),.061,.27);
            const double Fold=Rub.Band(Noise(N-At*859),.009,.049);
            const double Drag=.81+.19*std::sin(42.*U+12.*U*U);
            return Gain*Pressure*Pressure*Drag*(3610.*Fibers+5870.*Fold);
        });
    };
    Brush(202,437,From,.73);
    Brush(561,215,From,1.12);
    Tap(Out,677,From,.24,173.);
    Tap(Out,749,From*.73,.072,689.,true);
    Brush(874,343,-From,.67);
    Tap(Out,1214,-From,.21,204.);
    Brush(1392,402,From,.61);
    Tap(Out,1847,-From*.43,.065,582.,true);
    Tap(Out,1894,-From*.37,.49,122.);
    Tap(Out,1912,From*.31,.19,155.);
    Brush(1941,428,-From,.78);
    return Out;
}

inline std::vector<int16_t> Sound(const Take& V,const PosadkaSound::Master* Master=nullptr)
{
    using namespace Detail;
    switch (V.Now)
    {
    case Phase::Entry:
    {
        auto Out=Booth(V.Now,8000);
        if (V.Deal==1) Garage::Detail::Key(Out,212,.44,.69,true);
        else PosadkaProof::Foley::Detail::Shoes(Out,248,.47,.81);
        Tap(Out,2171,-.32,.69,181.);
        Letter(Out,2817,448,-.15,.53);
        Tap(Out,3940,.23,.66,247.,true);
        Microphone(Out,5594,.26);
        Tap(Out,7137,-.31,.47,314.);
        return Out;
    }
    case Phase::Listen:case Phase::Mix:
    {
        const bool Both=V.Now==Phase::Mix;
        auto Out=Booth(V.Now,Both ? 8000:4000);
        Tap(Out,76,Both ? .07:V.Friend ? .48:-.48,.69,284.,true);
        for (bool Ch:{false,true}) if (Both || V.Friend==Ch) Slider(Out,Ch,Both ? 4100:2900);
        Monitor(Out,V,Master);
        if (Both)
        {
            Tap(Out,3983,.41,.49,304.,true);
            Letter(Out,6552,473,-.19,.38);
            Tap(Out,7690,.41,.37,304.);
        }
        return Out;
    }
    case Phase::Cue:
    {
        auto Out=Booth(V.Now,3000);
        Tap(Out,117,.27,.51,238.);
        Signal(Out);
        return Out;
    }
    case Phase::Miss:
    {
        auto Out=Booth(V.Now,2000);
        Tap(Out,57,.22,.62,236.,true);
        Tap(Out,1664,.22,.47,204.);
        return Out;
    }
    case Phase::Answer:
    {
        auto Out=Booth(V.Now,8000);
        Tap(Out,34,-.17,.58,242.,true);
        if (V.Pick==3) Microphone(Out,108,-.22);
        if (V.Pick==2) Tap(Out,2987,.48,.78,239.,true);
        else Letter(Out,2627,616,.29,.53);
        Tap(Out,3934,.23,.46,273.);
        Letter(Out,6537,481,-.26,.61);
        return Out;
    }
    case Phase::Review:
    {
        auto Out=Booth(V.Now,4000);
        Tap(Out,1832,.23,.56,211.,true);
        if (V.Pick==2) PosadkaProof::Foley::Detail::Shoes(Out,2591,.63,.93);
        else Garage::Detail::Key(Out,3028,.49,.83,true);
        return Out;
    }
    default:return {};
    }
}
}
