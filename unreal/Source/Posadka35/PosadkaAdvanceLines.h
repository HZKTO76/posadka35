// №52 «Шумовой порог». Имя файла, реплика и говорящий идут из Take::Say.
#pragma once
#include "PosadkaAdvanceSound.h"
#include "PosadkaOpenAirLines.h"

namespace PosadkaAdvance::Dialogue
{
using PosadkaOpenAir::Dialogue::Limit;

inline const char* Actor(Voice Role)
{
    switch (Role)
    {
    case Voice::Tsarev:return "Tsarev";
    case Voice::Utug:return "Utug";
    case Voice::Victoria:return "Victoria";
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
    const auto& [Role,Key,Text]=L.Part;
    if (!Key || !*Key || L.StartMs<0 || L.StartMs%Limit || size_t(L.StartMs)*96>=Bed.size()) return false;
    if (Role!=Voice::Victoria)
    {
        using Person=PosadkaOpenAir::Voice;
        const auto Live=Role==Voice::Tsarev ? Person::Tsarev:Role==Voice::Utug ? Person::Utug:Person::None;
        return PosadkaOpenAir::Dialogue::Overlay(Bed,{{Key,Live},L.StartMs,Text},Data,Bytes);
    }
    if (!PosadkaOpenAir::Dialogue::Valid(Data,Bytes)) return false;
    // Телефон справа. Подрезаем низ и верх только у входящего голоса,
    // сигнал эфира и шумы мастерской идут напрямую в два канала.
    PosadkaCafe::WindowSound::Air Speaker;
    std::vector<uint8_t> Call(Bytes);
    for (size_t I=0;I<Bytes;I+=2)
    {
        const int Word=int(Data[I])+256*int(Data[I+1]);
        const double X=Speaker.Band(Word<32768 ? Word:Word-65536,.078,.62);
        const auto Y=uint16_t(std::lround(1.72*X/(1.+std::abs(X)/14100.)));
        Call[I]=uint8_t(Y);Call[I+1]=uint8_t(Y>>8);
    }
    const PosadkaConvoy::Dialogue::Line Mic{{},Key,Actor(Role),Text,L.StartMs,Limit,50,62};
    return PosadkaConvoy::Dialogue::Mix(Bed,Mic,Call.data(),Call.size());
}

template<class Loader>
inline std::vector<int16_t> Render(const Take& V,const PosadkaSound::Master* Master,Loader Load)
{
    auto Bed=Foley::Sound(V,Master);
    Take At=V;
    for (int I=0;I<int(Bed.size()/(Limit*96));++I)
    {
        At.T=I*(Limit*.001);
        const auto Part=At.Say();
        if (Part.Actor!=Voice::None && *Part.Id) Load(Bed,Line{Part,I*Limit});
    }
    return Bed;
}

std::vector<int16_t> Play(const Take& V,const PosadkaSound::Master* Master=nullptr);
}
