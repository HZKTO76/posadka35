// №84. Те же люди в том же помещении, чистые дубли PCM16 LE, моно 24 кГц.
#pragma once
#include "PosadkaPriceSound.h"
#include "PosadkaWharfLines.h"

namespace PosadkaPrice::Dialogue
{
inline constexpr int Limit=Foley::BeatMs;
static_assert(Limit==PosadkaWharf::Dialogue::Limit);

inline constexpr PosadkaWharf::Voice RoomVoice(Voice Role)
{
    using Prior=PosadkaWharf::Voice;
    switch (Role)
    {
    case Voice::Utug:return Prior::Utug;
    case Voice::Tsarev:return Prior::Tsarev;
    case Voice::Batya:return Prior::Batya;
    case Voice::Gosha:return Prior::Gosha;
    default:return Prior::None;
    }
}
inline constexpr const char* Actor(Voice Role)
{
    return PosadkaWharf::Dialogue::Actor(RoomVoice(Role));
}

struct Line
{
    Word Part;
    int StartMs;
};

inline bool Overlay(std::vector<int16_t>& Bed,const Line& L,const uint8_t* Data,size_t Bytes)
{
    // Переиспользуем акустику сцены №83. На причале слышат обещание,
    // у стойки герои продолжают слышать Гошу напрямую.
    const auto& [Role,Id,Text,Silent]=L.Part;
    return PosadkaWharf::Dialogue::Overlay(Bed,{{RoomVoice(Role),Id,Text,Silent},L.StartMs},Data,Bytes);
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
