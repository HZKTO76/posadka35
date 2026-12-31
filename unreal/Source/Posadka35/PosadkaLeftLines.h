// №68. Речь из прямого эфира, студии и телефона. Чистый моно PCM16 24 кГц.
#pragma once
#include "PosadkaLeftSound.h"
#include "PosadkaOpenAirLines.h"

namespace PosadkaLeft::Dialogue
{
inline constexpr int Limit=Foley::BeatMs;
inline constexpr const char* Actor(Voice Who)
{
    switch (Who)
    {
    case Voice::Tsarev:return "Tsarev";
    case Voice::Utug:return "Utug";
    case Voice::Bpanchik:return "Bpanchik";
    case Voice::Engineer:return "Engineer";
    default:return "";
    }
}

struct Line
{
    Word Part;
    int StartMs;
};

inline bool Relay(const Word& W){return W.Id && std::string_view(W.Id).starts_with("m67_");}

inline bool Overlay(std::vector<int16_t>& Bed,const Line& L,const uint8_t* Data,size_t Bytes)
{
    const auto& W=L.Part;
    if (W.Silent || !W.Id || !*W.Id || !*Actor(W.Actor) || L.StartMs<0 || L.StartMs%Limit ||
        (size_t(L.StartMs)+Limit)*96>Bed.size()) return false;
    // Царёв рядом с микрофоном. Сходка в левом мониторе, отдельный звонок справа.
    const bool Feed=Relay(W),Live=W.Actor==Voice::Tsarev;
    const PosadkaConvoy::Dialogue::Line Mic{{},W.Id,Actor(W.Actor),W.Text,L.StartMs,Limit,
        Live ? 61:Feed ? 66:48,Live ? 59:Feed ? 42:64};
    if (Live) return PosadkaOpenAir::Dialogue::Valid(Data,Bytes,Limit) &&
        PosadkaConvoy::Dialogue::Mix(Bed,Mic,Data,Bytes);
    using Link=PosadkaOpenAir::Dialogue::Link;
    return PosadkaOpenAir::Dialogue::Transmit(Bed,Mic,Data,Bytes,Feed ? Link::Monitor:Link::Phone);
}

template<class Loader>
inline std::vector<int16_t> Render(const Take& V,const PosadkaSound::Master* Source,Loader Load)
{
    auto Bed=Foley::Sound(V,Source);
    for (int I=0;I<V.Parts();++I)
    {
        const auto W=V.Say(I);
        if (!W.Silent && W.Actor!=Voice::None && W.Id && *W.Id) Load(Bed,Line{W,I*Limit});
    }
    return Bed;
}
std::vector<int16_t> Play(const Take& V,const PosadkaSound::Master* Source=nullptr);
}
