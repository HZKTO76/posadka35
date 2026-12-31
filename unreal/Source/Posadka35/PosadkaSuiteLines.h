// №60. Окна соответствуют нарезке сцены. Входной моно PCM16 24 кГц.
#pragma once
#include "PosadkaSuiteSound.h"
#include "PosadkaOpenAirLines.h"

namespace PosadkaSuite::Dialogue
{
inline constexpr int Limit=Foley::BeatMs;
inline constexpr const char* Actor(Voice Role)
{
    switch (Role)
    {
    case Voice::Tsarev:return "Tsarev";
    case Voice::Utug:return "Utug";
    case Voice::Vika:return "Vika";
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
        (size_t(L.StartMs)+Limit)*96>Bed.size())
        return false;

    // Общий ракурс смотрит через стол. Утюг слева, Царёв справа.
    const int Left=Role==Voice::Tsarev ? 54:Role==Voice::Utug ? 62:55;
    const int Right=Role==Voice::Tsarev ? 62:Role==Voice::Utug ? 54:59;
    const PosadkaConvoy::Dialogue::Line Mic{{},Id,Actor(Role),Text,L.StartMs,Limit,Left,Right};
    // Голос Вики звучит из динамика на стойке. Полосу динамика применяем к отдельной
    // фразе до сведения с шумом гостиницы.
    if (Role==Voice::Vika)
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
        if (!Part.Silent && Part.Actor!=Voice::None && Part.Id && *Part.Id) Load(Bed,Line{Part,I*Limit});
    }
    return Bed;
}
std::vector<int16_t> Play(const Take& V);
}
