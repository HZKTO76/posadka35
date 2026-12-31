// №65. Дубли на берегу и звонок Антона, моно PCM16 LE 24 кГц.
#pragma once
#include "PosadkaHeirSound.h"
#include "PosadkaOpenAirLines.h"

namespace PosadkaHeir::Dialogue
{
inline constexpr int Limit=Foley::BeatMs;
inline constexpr const char* Actor(Voice Role)
{
    switch (Role)
    {
    case Voice::Tsarev:return "Tsarev";
    case Voice::Utug:return "Utug";
    case Voice::Roma:return "Roma";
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
        (size_t(L.StartMs)+Limit)*96>Bed.size() || !PosadkaOpenAir::Dialogue::Valid(Data,Bytes,Limit))
        return false;

    // Утюг и телефон слева, Царёв справа, Рома по центру.
    const int Left=Role==Voice::Tsarev ? 52:Role==Voice::Utug ? 64:Role==Voice::Anton ? 61:59;
    const int Right=Role==Voice::Tsarev ? 64:Role==Voice::Utug ? 52:Role==Voice::Anton ? 46:59;
    const PosadkaConvoy::Dialogue::Line Mic{{},Id,Actor(Role),Text,L.StartMs,Limit,Left,Right};
    if (Role!=Voice::Anton) return PosadkaConvoy::Dialogue::Mix(Bed,Mic,Data,Bytes);

    // Уменьшаем полосу и динамический диапазон только у голоса в телефоне.
    PosadkaCafe::WindowSound::Air Speaker;
    std::vector<uint8_t> Call(Bytes);
    for (size_t I=0;I<Bytes;I+=2)
    {
        const int Bits=int(Data[I])+256*int(Data[I+1]);
        const double X=Speaker.Band(Bits<32768 ? Bits:Bits-65536,.078,.62);
        const auto Y=uint16_t(std::lround(1.72*X/(1.+std::abs(X)/14100.)));
        Call[I]=uint8_t(Y);Call[I+1]=uint8_t(Y>>8);
    }
    return PosadkaConvoy::Dialogue::Mix(Bed,Mic,Call.data(),Call.size());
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
