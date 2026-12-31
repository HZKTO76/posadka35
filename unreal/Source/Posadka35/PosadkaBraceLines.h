// №56 «Держи дверь». Семь голосов на лестнице банка, без обработки связи.
#pragma once
#include "PosadkaBraceSound.h"
#include "PosadkaOpenAirLines.h"

namespace PosadkaBrace::Dialogue
{
using PosadkaOpenAir::Dialogue::Limit;
inline constexpr const char* Actor(Voice Role)
{
    switch (Role)
    {
    case Voice::Tsarev:return "Tsarev";
    case Voice::Utug:return "Utug";
    case Voice::Anton:return "Anton";
    case Voice::Guard:return "Guard";
    case Voice::Bpanchik:return "Bpanchik";
    case Voice::Cashier:return "Cashier";
    case Voice::Elder:return "Elder";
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
    // Антон в проходе, Царёв у левого косяка. Утюг и Бпанчик у правого.
    int Left=57,Right=57;
    switch (Role)
    {
    case Voice::Anton:Left=60;Right=49;break;
    case Voice::Tsarev:Left=62;Right=55;break;
    case Voice::Guard:Left=51;Right=59;break;
    case Voice::Utug:Left=55;Right=62;break;
    case Voice::Bpanchik:Left=51;Right=62;break;
    default:break;
    }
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
