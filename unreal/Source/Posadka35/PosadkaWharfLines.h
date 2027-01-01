// №83. Дом судоходства. Чистые дубли PCM16 LE, моно 24 кГц.
#pragma once
#include "PosadkaWharfSound.h"
#include "PosadkaOpenAirLines.h"

namespace PosadkaWharf::Dialogue
{
inline constexpr int Limit=Foley::BeatMs;
inline constexpr const char* Actor(Voice Role)
{
    switch (Role)
    {
    case Voice::Utug:return "Utug";
    case Voice::Tsarev:return "Tsarev";
    case Voice::Batya:return "Batya";
    case Voice::Gosha:return "Gosha";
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

    // Гоша у открытой двери, за ним короткое отражение от лестницы.
    // Батя остаётся за матовым стеклом. У обоих слышны низкие частоты.
    const PosadkaConvoy::Dialogue::Line Mic{{},Id,Actor(Role),Text,L.StartMs,Limit,
        Role==Voice::Utug ? 66:Role==Voice::Batya ? 58:Role==Voice::Gosha ? 43:55,
        Role==Voice::Utug ? 54:Role==Voice::Batya ? 58:Role==Voice::Gosha ? 66:64};
    if (Role==Voice::Batya || Role==Voice::Gosha)
    {
        const bool Glass=Role==Voice::Batya;
        PosadkaCafe::WindowSound::Air Panel;
        std::vector<uint8_t> Hall(Bytes);
        const auto Sample=[&](size_t At)
        {
            const int Bits=int(Data[At])+256*int(Data[At+1]);
            return Bits<32768 ? Bits:Bits-65536;
        };
        constexpr size_t Bounce=48*17;
        for (size_t I=0;I<Bytes;I+=2)
        {
            const double Direct=Sample(I);
            const double Echo=I>=Bounce ? Sample(I-Bounce):0.;
            const double Speech=Glass ? .98*Panel.Band(Direct,.008,.32):
                .92*Direct+.14*Panel.Band(Echo,.014,.62);
            const auto S=uint16_t(std::clamp(std::lround(Speech),-32766L,32766L));
            Hall[I]=uint8_t(S);Hall[I+1]=uint8_t(S>>8);
        }
        return PosadkaConvoy::Dialogue::Mix(Bed,Mic,Hall.data(),Bytes);
    }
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
