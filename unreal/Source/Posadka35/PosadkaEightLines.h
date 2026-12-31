// №57. Камера встречает друзей по обе стороны шторы. Антон кричит из прохода.
#pragma once
#include "PosadkaEightSound.h"
#include "PosadkaOpenAirLines.h"

namespace PosadkaEight::Dialogue
{
using PosadkaOpenAir::Dialogue::Limit;
inline constexpr const char* Actor(Voice Role)
{
    switch (Role)
    {
    case Voice::Tsarev:return "Tsarev";
    case Voice::Utug:return "Utug";
    case Voice::Anton:return "Anton";
    default:return "";
    }
}
struct Line
{
    Take::Word Part;
    int StartMs;
};

inline bool Overlay(std::vector<int16_t>& Bed,const Line& L,const uint8_t* Data,size_t Bytes)
{
    const auto [Role,Key,Text]=L.Part;
    if (!Key || !*Key || !*Actor(Role) || L.StartMs<0 || L.StartMs%Limit ||
        size_t(L.StartMs)*96>=Bed.size()) return false;
    if (!PosadkaOpenAir::Dialogue::Valid(Data,Bytes)) return false;
    // Оба героя звучат с точки съёмки, без телефонного фильтра.
    if (Role==Voice::Anton)
    {
        // За углом прямая речь тише. Короткое отражение от пролёта
        // подмешивается только к голосу в пределах исходного дубля.
        std::vector<uint8_t> Hall(Bytes);
        const auto Read=[&](size_t I)
        {
            const int Value=int(Data[I])+256*int(Data[I+1]);
            return Value<32768 ? Value:Value-65536;
        };
        constexpr size_t Delay=48*31;
        for (size_t I=0;I<Bytes;I+=2)
        {
            const auto Value=uint16_t((4*Read(I)+(I>=Delay ? Read(I-Delay):0))/5);
            Hall[I]=uint8_t(Value);Hall[I+1]=uint8_t(Value>>8);
        }
        const PosadkaConvoy::Dialogue::Line Far{{},Key,Actor(Role),Text,L.StartMs,Limit,53,46};
        return PosadkaConvoy::Dialogue::Mix(Bed,Far,Hall.data(),Bytes);
    }
    const int Left=Role==Voice::Tsarev ? 62:55;
    const int Right=Role==Voice::Tsarev ? 55:62;
    const PosadkaConvoy::Dialogue::Line Mic{{},Key,Actor(Role),Text,L.StartMs,Limit,Left,Right};
    return PosadkaConvoy::Dialogue::Mix(Bed,Mic,Data,Bytes);
}

template<typename Loader>
inline std::vector<int16_t> Render(const Take& V,Loader Load)
{
    auto Bed=Foley::Sound(V);
    Take At=V;
    for (int I=0;I<int(Bed.size()/(Limit*96));++I)
    {
        At.T=I*(Limit*.001);
        const auto Part=At.Say();
        if (Part.Actor!=Voice::None && Part.Id && *Part.Id) Load(Bed,Line{Part,I*Limit});
    }
    return Bed;
}

std::vector<int16_t> Play(const Take& V);
}
