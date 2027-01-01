// №77. В коридоре «Севера», моно PCM16 LE 24 кГц.
#pragma once
#include "PosadkaLotSound.h"
#include "PosadkaOpenAirLines.h"

namespace PosadkaLot::Dialogue
{
inline constexpr int Limit=Foley::BeatMs;
inline constexpr const char* Actor(Voice Role)
{
    switch (Role)
    {
    case Voice::Utug:return "Utug";
    case Voice::Tsarev:return "Tsarev";
    case Voice::Vika:return "Vika";
    case Voice::Anton:return "Anton";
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
        (size_t(L.StartMs)+Limit)*96>Bed.size()) return false;

    // Царёв и Утюг в коридоре. Вика справа, за неплотно прикрытой
    // дверью. Антон отвечает только по телефону.
    const bool Near=Role==Voice::Tsarev;
    const bool Room=Role==Voice::Vika;
    const bool Call=Role==Voice::Anton;
    const PosadkaConvoy::Dialogue::Line Mic{{},Id,Actor(Role),Text,L.StartMs,Limit,
        Call ? 61:Room ? 42:Near ? 64:56,Call ? 55:Room ? 55:Near ? 55:64};
    if (Call)
        return PosadkaOpenAir::Dialogue::Transmit(Bed,Mic,Data,Bytes,PosadkaOpenAir::Dialogue::Link::Phone);
    if (!PosadkaOpenAir::Dialogue::Valid(Data,Bytes,Limit)) return false;
    if (!Room) return PosadkaConvoy::Dialogue::Mix(Bed,Mic,Data,Bytes);

    // Створка гасит верхние частоты. Отражение от косяка через 4 мс
    // остаётся внутри исходного речевого окна, PCM на диске не меняется.
    std::vector<uint8_t> Behind(Bytes);
    double Dull=0.;
    const auto Sample=[&](size_t N)
    {
        const int X=Data[N]+256*int(Data[N+1]);
        return X<32768 ? X:X-65536;
    };
    for (size_t N=0;N<Bytes;N+=2)
    {
        Dull+=.46*(Sample(N)-Dull);
        const auto Y=uint16_t(std::lround(.86*Dull+(N>=192 ? .14*Sample(N-192):0.)));
        Behind[N]=uint8_t(Y);Behind[N+1]=uint8_t(Y>>8);
    }
    return PosadkaConvoy::Dialogue::Mix(Bed,Mic,Behind.data(),Bytes);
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
// №82. Воспроизводим только первое окно с диска Утюга и ответный звук
// с линии Ромы. Остальные реплики №77 даже не загружаются.
template<class Loader>
inline std::vector<int16_t> Compare(Loader Load)
{
    auto Track=Foley::Detail::Hall(4000,0);
    Foley::Key(Track,Foley::KeyMs);
    Load(Track,Line{Cue(Phase::After,0,false,false,true,2),0});
    Foley::Key(Track,Limit+Foley::KeyMs);
    return Track;
}
std::vector<int16_t> Play(const Take& V);
std::vector<int16_t> Compare();
}
