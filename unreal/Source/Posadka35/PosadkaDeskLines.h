// №91. Утюг и прокурор у стола. Царёв слышен через стену.
// Запись адвоката из №90 загружается отдельно в OfferPlayback.
#pragma once
#include "PosadkaDeskSound.h"
#include "PosadkaOpenAirLines.h"

namespace PosadkaDesk::Dialogue
{
inline constexpr const char* Actor(Voice Role)
{
    switch (Role)
    {
    case Voice::Tsarev:return "Tsarev";
    case Voice::Utug:return "Utug";
    case Voice::Prosecutor:return "Prosecutor";
    case Voice::Ilya:return "Ilya";
    default:return "";
    }
}
inline constexpr int Delay(std::string_view Id){return Id=="m91_two" ? 700:0;}
inline constexpr int Limit(std::string_view Id){return Id=="m91_place" ? 2300:Foley::BeatMs-Delay(Id);}
struct Line
{
    Word Part;
    int StartMs;
};
inline bool Overlay(std::vector<int16_t>& Bed,const Line& L,const uint8_t* Data,size_t Bytes)
{
    const auto& [Role,Id,Text,Silent]=L.Part;
    if (Silent || !Id || !std::string_view(Id).starts_with("m91_") || !*Actor(Role) || Role==Voice::Ilya ||
        L.StartMs<0 || L.StartMs%Foley::BeatMs!=Delay(Id) ||
        (size_t(L.StartMs)+Limit(Id))*96>Bed.size() ||
        !PosadkaOpenAir::Dialogue::Valid(Data,Bytes,Limit(Id))) return false;
    const PosadkaConvoy::Dialogue::Line Mic{{},Id,Actor(Role),Text,L.StartMs,Limit(Id),
        Role==Voice::Utug ? 66:Role==Voice::Tsarev ? 48:56,
        Role==Voice::Utug ? 54:Role==Voice::Tsarev ? 68:63};
    if (Role!=Voice::Tsarev) return PosadkaConvoy::Dialogue::Mix(Bed,Mic,Data,Bytes);

    // Перегородка гасит верхние частоты. Короткое отражение через 23 мс
    // обрезается вместе с дублем, не затрагивая следующую реплику.
    PosadkaCafe::WindowSound::Air Panel;
    const auto Sample=[&](size_t I)
    {
        const int Bits=int(Data[I])+256*int(Data[I+1]);
        return Bits<32768 ? Bits:Bits-65536;
    };
    std::vector<uint8_t> Filtered(Bytes);
    constexpr size_t Echo=48*23;
    for (size_t I=0;I<Bytes;I+=2)
    {
        const double VoiceIn=.79*Sample(I)+(I>=Echo ? .14*Sample(I-Echo):0.);
        const auto Y=uint16_t(std::clamp(std::lround(Panel.Band(VoiceIn,.012,.34)),-32766L,32766L));
        Filtered[I]=uint8_t(Y);Filtered[I+1]=uint8_t(Y>>8);
    }
    return PosadkaConvoy::Dialogue::Mix(Bed,Mic,Filtered.data(),Bytes);
}

template<class Loader>
inline std::vector<int16_t> Render(const Take& V,Loader Load)
{
    auto Bed=Foley::Sound(V);
    if (V.Now==Phase::Copy) return Bed;
    for (int I=0;I<V.Parts();++I)
    {
        const auto Part=V.Say(I);
        if (!Part.Silent && Part.Actor!=Voice::None && Part.Id && *Part.Id)
            Load(Bed,Line{Part,I*Foley::BeatMs+Delay(Part.Id)});
    }
    return Bed;
}
std::vector<int16_t> Play(const Take& V);
}
