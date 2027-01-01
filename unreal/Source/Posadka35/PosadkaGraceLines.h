// №85. Чистые PCM16 LE 24 кГц. Гоша говорит у стекла и с плёнки.
#pragma once
#include "PosadkaGraceSound.h"
#include "PosadkaOpenAirLines.h"

namespace PosadkaGrace::Dialogue
{
inline constexpr int Limit=Foley::BeatMs;
inline constexpr const char* Actor(Voice Role)
{
    switch (Role)
    {
    case Voice::Utug:return "Utug";
    case Voice::Tsarev:return "Tsarev";
    case Voice::Gosha:return "Gosha";
    default:return "";
    }
}
inline bool Recorded(const Word& W)
{
    return W.Actor==Voice::Gosha && W.Id && std::string_view(W.Id)=="m85_tape";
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

    const bool Tape=Recorded(L.Part);
    const PosadkaConvoy::Dialogue::Line Mic{{},Id,Actor(Role),Text,L.StartMs,Limit,
        Role==Voice::Utug ? 66:Role==Voice::Tsarev ? 55:Tape ? 54:43,
        Role==Voice::Utug ? 54:Role==Voice::Tsarev ? 64:Tape ? 61:66};
    if (Role!=Voice::Gosha) return PosadkaConvoy::Dialogue::Mix(Bed,Mic,Data,Bytes);

    // Вживую слышно короткое отражение от стекла справа. У настольного
    // динамика полоса уже, а пики притупляет насыщение плёнки.
    PosadkaCafe::WindowSound::Air Filter;
    std::vector<uint8_t> Hall(Bytes);
    const auto Read=[&](size_t At)
    {
        const int Bits=int(Data[At])+256*int(Data[At+1]);
        return Bits<32768 ? Bits:Bits-65536;
    };
    constexpr size_t Bounce=48*11;
    for (size_t I=0;I<Bytes;I+=2)
    {
        const double Direct=Read(I);
        const double Echo=I>=Bounce ? Read(I-Bounce):0.;
        const double Sample=Tape ? 25100.*std::tanh(Filter.Band(Direct,.048,.49)/23100.):
            .93*Direct+.12*Filter.Band(Echo,.011,.69);
        const auto S=uint16_t(std::clamp(std::lround(Sample),-32766L,32766L));
        Hall[I]=uint8_t(S);Hall[I+1]=uint8_t(S>>8);
    }
    return PosadkaConvoy::Dialogue::Mix(Bed,Mic,Hall.data(),Bytes);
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
