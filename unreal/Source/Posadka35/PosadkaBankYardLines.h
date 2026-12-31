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
    if (!Key || !*Key || !*Actor(Role) || L.StartMs!=0) return false;
    const int Left=Role==Voice::Utug ? 64:Role==Voice::Tsarev ? 51:48;
    const int Right=Role==Voice::Utug ? 51:Role==Voice::Tsarev ? 64:57;
    const PosadkaConvoy::Dialogue::Line Mic{{},Key,Actor(Role),Text,L.StartMs,DurationMs,Left,Right};
    // Удаляем низ и верх только из голоса на линии. Стереофон остаётся широким.
    if (Role==Voice::Kasper)
        return PosadkaOpenAir::Dialogue::Transmit(Bed,Mic,Data,Bytes,PosadkaOpenAir::Dialogue::Link::Phone);
    return PosadkaOpenAir::Dialogue::Valid(Data,Bytes,DurationMs) &&
        PosadkaConvoy::Dialogue::Mix(Bed,Mic,Data,Bytes);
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
