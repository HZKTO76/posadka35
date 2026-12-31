// №48 «Сорванный куплет». Те же метки для звука и выдачи листов актёрам.
#pragma once
#include "PosadkaOpenAirSound.h"
#include "PosadkaConvoyLines.h"
#include <string_view>

namespace PosadkaOpenAir::Dialogue
{
inline constexpr int Limit=2000;
inline constexpr const char* Actors[]={"","Tsarev","Utug","Anton","Crowd"};
struct Cue
{
    const char* Key=nullptr;
    Voice Role=Voice::None;
};

// Ключ отражает событие. В частности, разные исполнители отвечают на
// одну и ту же строчку. Два «Харовск!» зала используют один дубль.
inline Cue Select(const Take& V,int Slot)
{
    if (Slot<0 || Slot>=4) return {};
    const bool Change=V.Pick==2;
    switch (V.Now)
    {
    case Phase::Entrance:
        if (Slot>2) return {};
        if (!Slot) return {V.Tow ? "m48_tow":V.Single ? "m48_missing":"m48_engineer",Voice::Anton};
        if (Slot==1) return {V.Tow ? "m48_strap":V.Single ? "m48_front_row":"m48_even",Voice::Utug};
        return {V.Coin ? "m48_yard":"m48_verse",Voice::Tsarev};
    case Phase::Check:return Slot==1 ? Cue{"m48_laptop",Voice::Utug}:Cue{};
    case Phase::Drop:
        if (Slot) return {};
        return {Change ? "m48_ring":V.Single ? "m48_clap":"m48_tap",Voice::Utug};
    case Phase::Miss:return Slot ? Cue{}:Cue{"m48_nod",Voice::Utug};
    case Phase::Play:
        if (!Slot) return {Change ? "m48_gate":"m48_lower",Voice::Tsarev};
        if (Slot==2) return {Change ? "m48_table":"m48_friends",Voice::Tsarev};
        if (V.Single) return {!Change ? "m48_crowd_city":Slot==1 ? "m48_crowd_change":"m48_crowd_more",Voice::Crowd};
        if (Slot==1) return {Change ? "m48_change":"m48_city",Voice::Utug};
        return {Change ? "m48_more":"m48_beside",Voice::Utug};
    case Phase::Offer:
        if (Slot>2) return {};
        if (Slot==1) return {"m48_disc",Voice::Utug};
        return {Slot ? "m48_decide":"m48_job",Voice::Anton};
    case Phase::Review:
        if (Slot || (V.Deal!=1 && V.Deal!=2)) return {};
        return {V.Deal==1 ? "m48_both":"m48_private",Voice::Tsarev};
    default:return {};
    }
}

struct Line
{
    Cue Part;
    int StartMs;
    const char* Text;
};

// При испорченном файле не приглушаем фон. Проверяем те же границы,
// что в VoiceDelivery.py, до записи первого отсчёта в стереобуфер.
inline bool Valid(const uint8_t* Data,size_t Bytes,int MaxMs=Limit)
{
    if (!Data || MaxMs<100 || Bytes%2 || Bytes<48*100 || Bytes>48*size_t(MaxMs)) return false;
    const std::string_view Tag(reinterpret_cast<const char*>(Data),4);
    if (Tag=="RIFF" || Tag=="OggS" || Tag=="fLaC" || Tag.substr(0,3)=="ID3") return false;
    int64_t Energy=0;
    for (size_t I=0;I<Bytes;I+=2)
    {
        const int Bits=int(Data[I])+256*int(Data[I+1]);
        const int Value=Bits<32768 ? Bits:Bits-65536;
        if (std::abs(Value)>=32767) return false;
        Energy+=int64_t(Value)*Value;
    }
    return Energy>=180*180*int64_t(Bytes/2);
}

// Дорожку связи формируем в игре. Фильтр работает только на моно
// источнике и сбрасывается для каждого дубля, без хвоста в следующей фразе.
enum class Link {Phone,HandsFree,Monitor,Playback};
inline bool Transmit(std::vector<int16_t>& Bed,const PosadkaConvoy::Dialogue::Line& Mic,
                     const uint8_t* Data,size_t Bytes,Link Via)
{
    if (!Valid(Data,Bytes,Mic.LimitMs)) return false;
    struct Response {double Lo,Hi,Gain,Knee;};
    const auto [Lo,Hi,Gain,Knee]=Via==Link::Monitor ? Response{.029,.84,1.39,22700.}:
        Via==Link::Playback ? Response{.073,.61,1.52,12400.}:
        Via==Link::HandsFree ? Response{.079,.611,1.63,14600.}:Response{.078,.62,1.72,14100.};
    PosadkaCafe::WindowSound::Air Speaker;
    std::vector<uint8_t> Call(Bytes);
    for (size_t I=0;I<Bytes;I+=2)
    {
        const int Bits=int(Data[I])+256*int(Data[I+1]);
        const double X=Speaker.Band(Bits<32768 ? Bits:Bits-65536,Lo,Hi);
        const auto Y=uint16_t(std::lround(Gain*X/(1.+std::abs(X)/Knee)));
        Call[I]=uint8_t(Y);Call[I+1]=uint8_t(Y>>8);
    }
    return PosadkaConvoy::Dialogue::Mix(Bed,Mic,Call.data(),Bytes);
}

inline bool Overlay(std::vector<int16_t>& Bed,const Line& L,const uint8_t* Data,size_t Bytes)
{
    if (!L.Part.Key || L.StartMs<0 || L.StartMs%Limit || size_t(L.StartMs)*96>=Bed.size() || !Valid(Data,Bytes)) return false;
    int Left=0,Right=0;
    switch (L.Part.Role)
    {
    case Voice::Tsarev:Left=60;Right=56;break;
    case Voice::Utug:Left=55;Right=60;break;
    case Voice::Anton:Left=55;Right=58;break;
    case Voice::Crowd:Left=Right=48;break;
    default:return false;
    }
    // Общий микшер №47 использует только окно и баланс каналов.
    const PosadkaConvoy::Dialogue::Line Speech{{},L.Part.Key,Actors[int(L.Part.Role)],L.Text,
        L.StartMs,Limit,Left,Right};
    return PosadkaConvoy::Dialogue::Mix(Bed,Speech,Data,Bytes);
}

template<class Loader>
inline std::vector<int16_t> Render(const Take& V,const PosadkaSound::Master* Master,Loader Load)
{
    auto Bed=Foley::Sound(V,Master);
    const bool Review=V.Now==Phase::Review;
    if (Review) Bed.resize(Limit*96);
    Take At=V;
    for (int I=0;I<int(Bed.size()/(Limit*96));++I)
    {
        const Cue C=Select(V,I);
        if (!C.Key) continue;
        At.T=I*(Limit*.001);
        if (At.Speaker()!=C.Role) continue;
        const bool Used=Load(Bed,Line{C,I*Limit,At.Line()});
        if (Review && Used) return Bed;
    }
    // После выбора нет шумового фона. Без записи очередь остаётся пустой.
    if (Review) return {};
    return Bed;
}

std::vector<int16_t> Play(const Take& V,const PosadkaSound::Master* Master=nullptr);
}
