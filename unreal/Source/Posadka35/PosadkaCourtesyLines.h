// №55. Четыре голоса в фойе. Первые две секунды темноты оставлены звукам зала.
#pragma once
#include "PosadkaCourtesySound.h"
#include "PosadkaOpenAirLines.h"

namespace PosadkaCourtesy::Dialogue
{
using PosadkaOpenAir::Dialogue::Limit;
inline constexpr const char* Actor(Voice Role)
{
    switch (Role)
    {
    case Voice::Tsarev:return "Tsarev";
    case Voice::Utug:return "Utug";
    case Voice::Anton:return "Anton";
    case Voice::Guard:return "Guard";
    default:return "";
    }
}
struct Line
{
    Take::Word Part;
    int StartMs;
};

inline bool Overlay(std::vector<int16_t>& Bed,const Line& L,const uint8_t* Data,size_t Bytes)
{
    const auto [Role,Key,Text]=L.Part;
    if (!Key || !*Key || !*Actor(Role) || L.StartMs<0 || L.StartMs%Limit ||
        size_t(L.StartMs)*96>=Bed.size()) return false;
    if (!PosadkaOpenAir::Dialogue::Valid(Data,Bytes)) return false;
    // Взгляд из фойе. Антон уже слева в проходе, сторож справа на лестнице.
    const int Left=Role==Voice::Anton ? 60:Role==Voice::Guard ? 51:Role==Voice::Tsarev ? 62:55;
    const int Right=Role==Voice::Anton ? 49:Role==Voice::Guard ? 59:Role==Voice::Tsarev ? 55:62;
    const PosadkaConvoy::Dialogue::Line Mic{{},Key,Actor(Role),Text,L.StartMs,Limit,Left,Right};
    return PosadkaConvoy::Dialogue::Mix(Bed,Mic,Data,Bytes);
}

template<typename Loader>
inline std::vector<int16_t> Render(const Take& V,Loader Load)
{
    auto Bed=Foley::Sound(V);
    Take At=V;
    for (int I=0;I<int(Bed.size()/(Limit*96));++I)
    {
        At.T=I*(Limit*.001);
        const auto Part=At.Say();
        if (Part.Actor!=Voice::None && Part.Id && *Part.Id) Load(Bed,Line{Part,I*Limit});
    }
    return Bed;
}

std::vector<int16_t> Play(const Take& V);
}
