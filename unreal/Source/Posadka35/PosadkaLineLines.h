// №81. В салоне оба героя, только голос Бати проходит через телефон.
#pragma once
#include "PosadkaLineSound.h"
#include "PosadkaOpenAirLines.h"

namespace PosadkaLine::Dialogue
{
inline constexpr int Limit=Foley::BeatMs;
inline constexpr const char* Actor(Voice Role)
{
    switch (Role)
    {
    case Voice::Utug:return "Utug";
    case Voice::Tsarev:return "Tsarev";
    case Voice::Batya:return "Batya";
    default:return "";
    }
}

struct Line
{
    Word Part;
    int StartMs;
};

inline bool Overlay(std::vector<int16_t>& Bed,const Line& L,const uint8_t* Data,size_t Bytes)
{
    const auto& [Role,Id,Text,Silent]=L.Part;
    if (Silent || !Id || !*Id || !*Actor(Role) || L.StartMs<0 || L.StartMs%Limit ||
        (size_t(L.StartMs)+Limit)*96>Bed.size() ||
        !PosadkaOpenAir::Dialogue::Valid(Data,Bytes,Limit)) return false;
    // Оба героя могут вести машину. Положение телефона смещено к консоли.
    const PosadkaConvoy::Dialogue::Line Mic{{},Id,Actor(Role),Text,L.StartMs,Limit,
        Role==Voice::Batya ? 53:60,Role==Voice::Batya ? 64:60};
    if (Role==Voice::Batya)
        return PosadkaOpenAir::Dialogue::Transmit(Bed,Mic,Data,Bytes,PosadkaOpenAir::Dialogue::Link::Phone);
    return PosadkaConvoy::Dialogue::Mix(Bed,Mic,Data,Bytes);
}

template<class Loader>
inline std::vector<int16_t> Render(Beat Part,const PosadkaChapters::Reading& B,int Pick,Loader Load)
{
    auto Bed=Foley::Sound(Part);
    for (int I=0;I<Parts(Part);++I)
    {
        const auto W=Cue(Part,I,B,Pick);
        if (!W.Silent && W.Actor!=Voice::None && W.Id && *W.Id)
            Load(Bed,Line{W,I*Limit});
    }
    return Bed;
}
std::vector<int16_t> Play(Beat Part,const PosadkaChapters::Reading& B,int Pick);
}
