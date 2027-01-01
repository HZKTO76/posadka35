// №89. На настиле слышны оба героя. После смены персонажа Утюг выходит в эфир.
// Файлы поставки содержат только чистую речь, PCM16 LE моно 24 кГц.
#pragma once
#include "PosadkaLandingSound.h"
#include "PosadkaOpenAirLines.h"

namespace PosadkaLanding::Dialogue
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
inline constexpr const char* Source(Phase P,Voice Role)
{
    return P==Phase::Distress && Role==Voice::Utug ? "radio":"direct";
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
        Role==Voice::Tsarev ? 65:52,Role==Voice::Tsarev ? 57:64};
    if (L.Scene==Phase::Distress && Role==Voice::Utug)
        return PosadkaOpenAir::Dialogue::Transmit(Bed,Mic,Data,Bytes,PosadkaOpenAir::Dialogue::Link::HandsFree);
    return PosadkaOpenAir::Dialogue::Valid(Data,Bytes,Limit) &&
        PosadkaConvoy::Dialogue::Mix(Bed,Mic,Data,Bytes);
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
