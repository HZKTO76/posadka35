// №67. Судья, Утюг и Бпанчик на сходке, моно PCM16 LE 24 кГц.
#pragma once
#include "PosadkaMeetSound.h"
#include "PosadkaOpenAirLines.h"

namespace PosadkaMeet::Dialogue
{
inline constexpr int Limit=Foley::BeatMs;
inline constexpr const char* Actor(Voice Role)
{
    switch (Role)
    {
    case Voice::Bpanchik:return "Bpanchik";
    case Voice::Utug:return "Utug";
    case Voice::Engineer:return "Engineer";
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
        (size_t(L.StartMs)+Limit)*96>Bed.size() || !PosadkaOpenAir::Dialogue::Valid(Data,Bytes,Limit))
        return false;

    // По оси камеры судья стоит слева, Бпанчик справа, Утюг по центру.
    const int Left=Role==Voice::Utug ? 61:Role==Voice::Engineer ? 65:50;
    const int Right=Role==Voice::Utug ? 59:Role==Voice::Engineer ? 50:65;
    const PosadkaConvoy::Dialogue::Line Mic{{},Id,Actor(Role),Text,L.StartMs,Limit,Left,Right};
    return PosadkaConvoy::Dialogue::Mix(Bed,Mic,Data,Bytes);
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
