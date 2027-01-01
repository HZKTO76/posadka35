// №82. У окна выдачи. Чистые дубли PCM16 LE, моно 24 кГц.
#pragma once
#include "PosadkaGiftSound.h"
#include "PosadkaOpenAirLines.h"

namespace PosadkaGift::Dialogue
{
inline constexpr int Limit=Foley::BeatMs;
inline constexpr const char* Actor(Voice Role)
{
    switch (Role)
    {
    case Voice::Utug:return "Utug";
    case Voice::Tsarev:return "Tsarev";
    case Voice::Batya:return "Batya";
    case Voice::Roma:return "Roma";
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

    // Друзья стоят перед окном. Рома в трубке Утюга, Батя правее
    // за шторкой. Оба фильтра локальны, в PCM на диске остаётся чистый голос.
    const bool Left=Role==Voice::Utug || Role==Voice::Roma;
    const PosadkaConvoy::Dialogue::Line Mic{{},Id,Actor(Role),Text,L.StartMs,Limit,
        Left ? 66:Role==Voice::Batya ? 44:55,Left ? 54:64};
    if (Role==Voice::Roma)
        return PosadkaOpenAir::Dialogue::Transmit(Bed,Mic,Data,Bytes,PosadkaOpenAir::Dialogue::Link::Phone);
    if (Role==Voice::Batya)
    {
        PosadkaCafe::WindowSound::Air Shade;
        std::vector<uint8_t> Window(Bytes);
        for (size_t I=0;I<Bytes;I+=2)
        {
            const int Bits=int(Data[I])+256*int(Data[I+1]);
            const double VoiceBand=Shade.Band(Bits<32768 ? Bits:Bits-65536,.009,.39);
            const auto S=uint16_t(std::clamp(std::lround(.95*VoiceBand),-32766L,32766L));
            Window[I]=uint8_t(S);Window[I+1]=uint8_t(S>>8);
        }
        return PosadkaConvoy::Dialogue::Mix(Bed,Mic,Window.data(),Bytes);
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
