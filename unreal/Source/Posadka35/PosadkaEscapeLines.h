// №58. Положение каждого говорящего определяется в момент реплики.
#pragma once
#include "PosadkaEscapeSound.h"
#include "PosadkaOpenAirLines.h"

namespace PosadkaEscape::Dialogue
{
inline constexpr const char* Actor(Voice Role)
{
    switch (Role)
    {
    case Voice::Tsarev:return "Tsarev";
    case Voice::Utug:return "Utug";
    case Voice::Roma:return "Roma";
    default:return "";
    }
}

struct Slot
{
    Cue Part;
    bool UtugDrives=false;
    int StartMs=0;
};

inline bool Overlay(std::vector<int16_t>& Bed,const Slot& L,const uint8_t* Data,size_t Bytes)
{
    const auto [Key,Role,Text]=L.Part;
    if (!Key || !*Key || !*Actor(Role) || L.StartMs!=0 ||
        !PosadkaOpenAir::Dialogue::Valid(Data,Bytes,DurationMs)) return false;
    const bool Driver=Role==(L.UtugDrives ? Voice::Utug:Voice::Tsarev);
    const int Left=Role==Voice::Roma ? 58:Driver ? 64:51;
    const int Right=Role==Voice::Roma ? 42:Driver ? 51:64;
    const PosadkaConvoy::Dialogue::Line Mic{{},Key,Actor(Role),Text,L.StartMs,DurationMs,Left,Right};
    return PosadkaConvoy::Dialogue::Mix(Bed,Mic,Data,Bytes);
}

template<typename Loader>
inline std::vector<int16_t> Render(Event E,bool UtugDrives,Loader Load)
{
    auto Bed=Foley::Sound(E,UtugDrives);
    if (!Bed.empty()) Load(Bed,Slot{Say(E),UtugDrives});
    return Bed;
}
std::vector<int16_t> Play(Event E,bool UtugDrives);
}
