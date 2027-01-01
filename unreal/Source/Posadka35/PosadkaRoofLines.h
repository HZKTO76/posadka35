// №86. Реплики на крыше идут с двух планов, Рома отвечает по телефону.
// Файлы поставки содержат только чистую речь, PCM16 LE моно 24 кГц.
#pragma once
#include "PosadkaRoofSound.h"
#include "PosadkaOpenAirLines.h"

namespace PosadkaRoof::Dialogue
{
inline constexpr int Limit=Foley::BeatMs;
inline constexpr const char* Actor(Voice Role)
{
    switch (Role)
    {
    case Voice::Utug:return "Utug";
    case Voice::Tsarev:return "Tsarev";
    case Voice::Gosha:return "Gosha";
    case Voice::LugMug:return "LugMug";
    case Voice::Roma:return "Roma";
    default:return "";
    }
}
inline constexpr bool Distant(Voice Role){return Role==Voice::Gosha || Role==Voice::LugMug;}
struct Line
{
    Word Part;
    int StartMs;
};

inline bool Overlay(std::vector<int16_t>& Bed,const Line& L,const uint8_t* Data,size_t Bytes)
{
    const auto& [Role,Id,Text,Silent]=L.Part;
    if (Silent || !Id || !*Id || !*Actor(Role) || L.StartMs<0 || L.StartMs%Limit ||
        (size_t(L.StartMs)+Limit)*96>Bed.size()) return false;

    const PosadkaConvoy::Dialogue::Line Mic{{},Id,Actor(Role),Text,L.StartMs,Limit,
        Role==Voice::Utug ? 66:Role==Voice::Tsarev ? 55:Role==Voice::Gosha ? 35:Role==Voice::LugMug ? 54:56,
        Role==Voice::Utug ? 54:Role==Voice::Tsarev ? 64:Role==Voice::Gosha ? 54:Role==Voice::LugMug ? 35:56};
    if (Role==Voice::Roma)
        return PosadkaOpenAir::Dialogue::Transmit(Bed,Mic,Data,Bytes,PosadkaOpenAir::Dialogue::Link::Phone);
    if (!PosadkaOpenAir::Dialogue::Valid(Data,Bytes,Limit)) return false;
    if (!Distant(Role)) return PosadkaConvoy::Dialogue::Mix(Bed,Mic,Data,Bytes);

    // За вентиляцией убывают верхние частоты. Расстояния до парапета
    // разные, первое отражение от бетона приходит с разной задержкой.
    PosadkaCafe::WindowSound::Air Edge;
    std::vector<uint8_t> Far(Bytes);
    const auto Read=[&](size_t At)
    {
        const int Bits=int(Data[At])+256*int(Data[At+1]);
        return Bits<32768 ? Bits:Bits-65536;
    };
    const size_t Bounce=48*(Role==Voice::Gosha ? 14:21);
    for (size_t I=0;I<Bytes;I+=2)
    {
        const double Echo=I>=Bounce ? Read(I-Bounce):0.;
        const double Sample=Edge.Band(.91*Read(I)+.12*Echo,.011,.62);
        const auto S=uint16_t(std::clamp(std::lround(Sample),-32766L,32766L));
        Far[I]=uint8_t(S);Far[I+1]=uint8_t(S>>8);
    }
    return PosadkaConvoy::Dialogue::Mix(Bed,Mic,Far.data(),Bytes);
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
