// №53. Утюг за рулём, Царёв справа. Голос Каспера идёт по телефону.
#pragma once
#include "PosadkaBankYardSound.h"
#include "PosadkaOpenAirLines.h"

namespace PosadkaBankYard::Dialogue
{
inline constexpr const char* Actor(Voice Role)
{
    switch (Role)
    {
    case Voice::Tsarev:return "Tsarev";
    case Voice::Utug:return "Utug";
    case Voice::Kasper:return "Kasper";
    default:return "";
    }
}

struct Slot
{
    Cue Part;
    int StartMs=0;
};

inline bool Overlay(std::vector<int16_t>& Bed,const Slot& L,const uint8_t* Data,size_t Bytes)
{
    const auto [Key,Role,Text]=L.Part;
    if (!Key || !*Key || !*Actor(Role) || L.StartMs!=0 ||
        !PosadkaOpenAir::Dialogue::Valid(Data,Bytes,DurationMs)) return false;
    const int Left=Role==Voice::Utug ? 64:Role==Voice::Tsarev ? 51:48;
    const int Right=Role==Voice::Utug ? 51:Role==Voice::Tsarev ? 64:57;
    const PosadkaConvoy::Dialogue::Line Mic{{},Key,Actor(Role),Text,L.StartMs,DurationMs,Left,Right};
    if (Role!=Voice::Kasper) return PosadkaConvoy::Dialogue::Mix(Bed,Mic,Data,Bytes);
    // Удаляем низ и верх только из голоса на линии. Стереофон остаётся широким.
    PosadkaCafe::WindowSound::Air Receiver;
    std::vector<uint8_t> Phone(Bytes);
    for (size_t I=0;I<Bytes;I+=2)
    {
        const int Bits=int(Data[I])+256*int(Data[I+1]);
        const double Sample=Receiver.Band(Bits<32768 ? Bits:Bits-65536,.079,.611);
        const auto Word=uint16_t(std::lround(1.63*Sample/(1.+std::abs(Sample)/14600.)));
        Phone[I]=uint8_t(Word);Phone[I+1]=uint8_t(Word>>8);
    }
    return PosadkaConvoy::Dialogue::Mix(Bed,Mic,Phone.data(),Bytes);
}

template<typename Loader>
inline std::vector<int16_t> Render(Event E,Loader Load)
{
    auto Bed=Foley::Sound(E);
    if (!Bed.empty()) Load(Bed,Slot{Say(E)});
    return Bed;
}
std::vector<int16_t> Play(Event E);
}
