// №51 «Доля за работу». Имена файлов и актёров берём из показа реплик.
#pragma once
#include "PosadkaStudioSound.h"
#include "PosadkaWindowLines.h"

namespace PosadkaStudio::Dialogue
{
using PosadkaOpenAir::Dialogue::Limit;

inline const char* Actor(Voice Role)
{
    switch (Role)
    {
    case Voice::Tsarev:return "Tsarev";
    case Voice::Utug:return "Utug";
    case Voice::Vika:return "Vika";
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
        using Person=PosadkaWindow::Voice;
        const auto Live=Role==Voice::Tsarev ? Person::Tsarev:Role==Voice::Utug ? Person::Utug:
            Role==Voice::Vika ? Person::Vika:Person::None;
        return PosadkaWindow::Dialogue::Overlay(Bed,{{Key,Live},L.StartMs,Text},Data,Bytes);
    }
    // Контрольный динамик Виктории над пультом. У него шире полоса,
    // чем у телефонного сообщения Вики, и голос в центре панорамы.
    const PosadkaConvoy::Dialogue::Line Mic{{},Key,Actor(Role),Text,L.StartMs,Limit,59,59};
    return PosadkaOpenAir::Dialogue::Transmit(Bed,Mic,Data,Bytes,PosadkaOpenAir::Dialogue::Link::Monitor);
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
