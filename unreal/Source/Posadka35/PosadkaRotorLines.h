// №88. Телефон на площадке, переговорное устройство в кабине и рация.
// Файлы поставки содержат только чистую речь, PCM16 LE моно 24 кГц.
#pragma once
#include "PosadkaRotorSound.h"
#include "PosadkaOpenAirLines.h"

namespace PosadkaRotor::Dialogue
{
inline constexpr int Limit=Foley::BeatMs;
inline constexpr const char* Actor(Voice Role)
{
    switch (Role)
    {
    case Voice::Utug:return "Utug";
    case Voice::Tsarev:return "Tsarev";
    case Voice::Roma:return "Roma";
    default:return "";
    }
}
inline constexpr const char* Source(Phase P,Voice Role)
{
    if (P==Phase::Entry) return Role==Voice::Utug ? "phone":"direct";
    return Role==Voice::Roma ? "radio":"headset";
}
struct Line
{
    Word Part;
    int StartMs;
    Phase Scene;
};

inline bool Overlay(std::vector<int16_t>& Bed,const Line& L,const uint8_t* Data,size_t Bytes)
{
    const auto& [Role,Id,Text,Silent]=L.Part;
    if (Silent || !Id || !*Id || !*Actor(Role) || L.StartMs<0 || L.StartMs%Limit ||
        (size_t(L.StartMs)+Limit)*96>Bed.size()) return false;

    const PosadkaConvoy::Dialogue::Line Mic{{},Id,Actor(Role),Text,L.StartMs,Limit,
        Role==Voice::Tsarev ? 65:Role==Voice::Utug ? 52:56,
        Role==Voice::Tsarev ? 57:Role==Voice::Utug ? 64:56};
    if (L.Scene==Phase::Entry && Role==Voice::Tsarev)
        return PosadkaOpenAir::Dialogue::Valid(Data,Bytes,Limit) &&
            PosadkaConvoy::Dialogue::Mix(Bed,Mic,Data,Bytes);

    using Link=PosadkaOpenAir::Dialogue::Link;
    const auto Channel=Role==Voice::Roma ? Link::HandsFree:L.Scene==Phase::Entry ? Link::Phone:Link::Monitor;
    return PosadkaOpenAir::Dialogue::Transmit(Bed,Mic,Data,Bytes,Channel);
}

template<class Loader>
inline std::vector<int16_t> Render(const Take& V,Loader Load)
{
    auto Bed=Foley::Sound(V);
    for (int I=0;I<V.Parts();++I)
    {
        const auto Part=V.Say(I);
        if (!Part.Silent && Part.Actor!=Voice::None && Part.Id && *Part.Id)
            Load(Bed,Line{Part,I*Limit,V.Now});
    }
    return Bed;
}
std::vector<int16_t> Play(const Take& V);
}
