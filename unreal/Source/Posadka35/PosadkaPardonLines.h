// №90. С площади слышны телефон, окно выдачи и приказ полицейского.
// В пентхаусе первая команда доносится из-за двери. Дубли без фильтров.
#pragma once
#include "PosadkaPardonSound.h"
#include "PosadkaOpenAirLines.h"

namespace PosadkaPardon::Dialogue
{
inline constexpr int Limit=Foley::BeatMs;
inline constexpr const char* Actor(Voice Role)
{
    switch (Role)
    {
    case Voice::Tsarev:return "Tsarev";
    case Voice::Utug:return "Utug";
    case Voice::Ilya:return "Ilya";
    case Voice::Gosha:return "Gosha";
    case Voice::Officer:return "Officer";
    default:return "";
    }
}
enum class Channel {Direct,Phone,Playback,Door};
inline constexpr Channel Path(Phase P,Voice Role,int Pick,int Slot)
{
    if (Role==Voice::Ilya) return Channel::Phone;
    if (P==Phase::Message && Role==Voice::Utug) return Pick==2 ? Channel::Playback:Channel::Phone;
    if (P==Phase::Raid && Role==Voice::Officer && Slot==1) return Channel::Door;
    return Channel::Direct;
}
struct Line
{
    Word Part;
    int StartMs;
    Channel Via;
};
inline bool Overlay(std::vector<int16_t>& Bed,const Line& L,const uint8_t* Data,size_t Bytes)
{
    const auto& [Role,Id,Text,Silent]=L.Part;
    if (Silent || !Id || !*Id || !*Actor(Role) || L.StartMs<0 || L.StartMs%Limit ||
        (size_t(L.StartMs)+Limit)*96>Bed.size()) return false;
    const PosadkaConvoy::Dialogue::Line Mic{{},Id,Actor(Role),Text,L.StartMs,Limit,
        Role==Voice::Tsarev ? 65:Role==Voice::Officer ? 63:52,
        Role==Voice::Tsarev ? 57:Role==Voice::Officer ? 63:64};
    if (L.Via==Channel::Phone || L.Via==Channel::Playback)
    {
        using Link=PosadkaOpenAir::Dialogue::Link;
        return PosadkaOpenAir::Dialogue::Transmit(Bed,Mic,Data,Bytes,
            L.Via==Channel::Phone ? Link::Phone:Link::Playback);
    }
    if (!PosadkaOpenAir::Dialogue::Valid(Data,Bytes,Limit)) return false;
    if (L.Via==Channel::Door)
    {
        PosadkaCafe::WindowSound::Air Panel;
        std::vector<uint8_t> Muffled(Bytes);
        for (size_t I=0;I<Bytes;I+=2)
        {
            const int Bits=int(Data[I])+256*int(Data[I+1]);
            const double Damp=.81*Panel.Band(Bits<32768 ? Bits:Bits-65536,.003,.29);
            const auto V=uint16_t(std::clamp(std::lround(Damp),-32766L,32766L));
            Muffled[I]=uint8_t(V);Muffled[I+1]=uint8_t(V>>8);
        }
        return PosadkaConvoy::Dialogue::Mix(Bed,Mic,Muffled.data(),Bytes);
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
            Load(Bed,Line{Part,I*Limit,Path(V.Now,Part.Actor,V.Pick,I)});
    }
    return Bed;
}
std::vector<int16_t> Play(const Take& V);
}
