// №64. Живые голоса в аппаратной и отдельная реплика на дорожке диска.
#pragma once
#include "PosadkaCinemaSound.h"
#include "PosadkaOpenAirLines.h"

namespace PosadkaCinema::Dialogue
{
inline constexpr int Limit(Voice Role){return Role==Voice::Mayor ? 1500:Foley::BeatMs;}
static_assert(Foley::BeatMs+Limit(Voice::Mayor)<Foley::LaughMs);

inline constexpr const char* Actor(Voice Role)
{
    switch (Role)
    {
    case Voice::Tsarev:return "Tsarev";
    case Voice::Utug:return "Utug";
    case Voice::Victoria:return "Victoria";
    case Voice::Mayor:return "Mayor";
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
    constexpr int Slot=Foley::BeatMs;
    if (Silent || !Id || !*Id || !*Actor(Role) || L.StartMs<0 || L.StartMs%Slot ||
        (size_t(L.StartMs)+Slot)*96>Bed.size() || !PosadkaOpenAir::Dialogue::Valid(Data,Bytes,Limit(Role)))
        return false;
    const bool Distant=Role==Voice::Mayor;
    const int Left=Distant ? 43:Role==Voice::Utug ? 52:Role==Voice::Tsarev ? 64:58;
    const int Right=Distant ? 37:Role==Voice::Utug ? 64:Role==Voice::Tsarev ? 52:58;
    const PosadkaConvoy::Dialogue::Line Mic{{},Id,Actor(Role),Text,L.StartMs,Limit(Role),Left,Right};
    if (!Distant) return PosadkaConvoy::Dialogue::Mix(Bed,Mic,Data,Bytes);

    // Голос мэра снят камерой у противоположной стены. Ослабляем крайние
    // частоты, добавляем раннее отражение внутри самой реплики. Через
    // 1,5 с остаётся только шум кинобудки и вдох у микрофона.
    if (L.StartMs!=Slot || std::string_view(Id)!="m64_pier") return false;
    PosadkaCafe::WindowSound::Air Recorder;
    std::array<double,24*29> Wall{};
    std::vector<uint8_t> Speech(Bytes);
    for (size_t I=0;I<Bytes;I+=2)
    {
        const int Bits=int(Data[I])+256*int(Data[I+1]);
        const double X=Recorder.Band(Bits<32768 ? Bits:Bits-65536,.043,.57);
        auto& Prev=Wall[(I/2)%Wall.size()];
        const double Sample=X+.21*Prev;
        Prev=X;
        const auto Y=uint16_t(std::lround(1.37*Sample/(1.+std::abs(Sample)/33500.)));
        Speech[I]=uint8_t(Y);
        Speech[I+1]=uint8_t(Y>>8);
    }
    return PosadkaConvoy::Dialogue::Mix(Bed,Mic,Speech.data(),Speech.size());
}

template<class Loader>
inline std::vector<int16_t> Render(const Take& V,const PosadkaSound::Master* Master,Loader Load)
{
    auto Bed=Foley::Sound(V,Master);
    for (int I=0;I<V.Parts();++I)
    {
        const auto Part=V.Say(I);
        if (!Part.Silent && Part.Actor!=Voice::None && Part.Id && *Part.Id)
            Load(Bed,Line{Part,I*Foley::BeatMs});
    }
    return Bed;
}
std::vector<int16_t> Play(const Take& V,const PosadkaSound::Master* Master=nullptr);
}
