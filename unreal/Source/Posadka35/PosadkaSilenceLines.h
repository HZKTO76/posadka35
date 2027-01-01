// №76. Гараж БПАН, моно PCM16 LE 24 кГц.
#pragma once
#include "PosadkaSilenceSound.h"
#include "PosadkaOpenAirLines.h"

namespace PosadkaSilence::Dialogue
{
inline constexpr int Limit=Foley::BeatMs;
inline constexpr const char* Actor(Voice Role)
{
    switch (Role)
    {
    case Voice::Utug:return "Utug";
    case Voice::Tsarev:return "Tsarev";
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
        (size_t(L.StartMs)+Limit)*96>Bed.size()) return false;

    // Друзья сидят у одного пульта. Разводим голоса по краям стереобазы.
    const bool Left=Role==Voice::Tsarev;
    const PosadkaConvoy::Dialogue::Line Mic{{},Id,Actor(Role),Text,L.StartMs,Limit,
        Left ? 64:55,Left ? 55:64};
    return PosadkaOpenAir::Dialogue::Valid(Data,Bytes,Limit) && PosadkaConvoy::Dialogue::Mix(Bed,Mic,Data,Bytes);
}

template<class Loader>
inline std::vector<int16_t> Render(const Take& V,Loader Load)
{
    auto Bed=Foley::Sound(V);
    for (int I=0;I<V.Parts();++I)
    {
        const auto Part=V.Say(I);
        if (!Part.Silent && Part.Actor!=Voice::None && Part.Id && *Part.Id)
            Load(Bed,Line{Part,I*Limit});
    }
    return Bed;
}
std::vector<int16_t> Play(const Take& V);
}
