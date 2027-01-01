// №78. Заброшенная студия, моно PCM16 LE 24 кГц.
#pragma once
#include "PosadkaSpoolSound.h"
#include "PosadkaOpenAirLines.h"

namespace PosadkaSpool::Dialogue
{
inline constexpr int Limit=Foley::BeatMs;
inline constexpr const char* Actor(Voice Role)
{
    switch (Role)
    {
    case Voice::Utug:return "Utug";
    case Voice::Tsarev:return "Tsarev";
    case Voice::Dyusha:return "Dyusha";
    case Voice::Engineer:return "Engineer";
    case Voice::Anton:return "Anton";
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

    // Утюг сидит слева у деки, Царёв рядом справа. По громкой связи
    // слышны Дюша и звукач, Антон появляется только в записях.
    const bool Deck=Role==Voice::Anton,Phone=Role==Voice::Dyusha || Role==Voice::Engineer;
    const bool Near=Role==Voice::Utug;
    const PosadkaConvoy::Dialogue::Line Mic{{},Id,Actor(Role),Text,L.StartMs,Limit,
        Deck ? 63:Phone ? 53:Near ? 66:56,Deck ? 54:Phone ? 62:Near ? 56:66};
    namespace Source=PosadkaOpenAir::Dialogue;
    if (Deck || Phone)
        return Source::Transmit(Bed,Mic,Data,Bytes,Deck ? Source::Link::Playback:Source::Link::HandsFree);
    return Source::Valid(Data,Bytes,Limit) && PosadkaConvoy::Dialogue::Mix(Bed,Mic,Data,Bytes);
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
