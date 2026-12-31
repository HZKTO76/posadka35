// №49 «Без копии». Сцена и лист актёрам используют одни и те же ключи.
#pragma once
#include "PosadkaContractSound.h"
#include "PosadkaOpenAirLines.h"

namespace PosadkaContract::Dialogue
{
namespace Concert=PosadkaOpenAir::Dialogue;
using Concert::Limit;
struct Cue
{
    const char* Key=nullptr;
    Voice Role=Voice::None;
};

inline Cue Select(const Take& V,int Slot)
{
    if (Slot<0 || Slot>=5) return {};
    switch (V.Now)
    {
    case Phase::Entry:
        if (Slot>2) return {};
        if (Slot==1) return {"m49_parking",Voice::Utug};
        return {Slot ? "m49_hurry":"m49_door",Voice::Anton};
    case Phase::Read:
        if (Slot>1) return {};
        return Slot ? Cue{"m49_insert",Voice::Anton}:Cue{"m49_fine",Voice::Utug};
    case Phase::Case:
        if (Slot>1) return {};
        return Slot ? Cue{"m49_no_copy",Voice::Utug}:Cue{"m49_copy",Voice::Anton};
    case Phase::Tape:
        if (!V.Public || Slot>1) return {};
        return Slot ? Cue{"m49_solo",Voice::Utug}:Cue{"m48_both",Voice::Playback};
    case Phase::Stamp:return Slot ? Cue{}:Cue{"m49_stamp",Voice::Anton};
    case Phase::Miss:return Slot ? Cue{}:Cue{"m49_retry",Voice::Utug};
    case Phase::Seal:
        if (Slot>1) return {};
        return Slot ? Cue{"m49_shake",Voice::Utug}:Cue{"m49_paid",Voice::Anton};
    case Phase::Answer:
        if (V.Pick<1 || V.Pick>3) return {};
        if (!Slot) return {V.Pick==1 ? "m49_wait":V.Pick==2 ? "m49_commit":"m49_lines",Voice::Utug};
        if (Slot==1) return V.Pick==2 ? Cue{"m49_remember",Voice::Anton}:
            Cue{V.Pick==1 ? "m49_read":"m49_forgot",Voice::Tsarev};
        if (Slot==2) return {V.Stamped ? "m49_zero":"m49_late",Voice::Anton};
        return Slot==3 ? Cue{"m49_reader",Voice::Utug}:Cue{"m49_club",Voice::Anton};
    case Phase::Review:
        if (Slot || V.Pick<1 || V.Pick>3) return {};
        return V.Pick==2 ? Cue{"m49_tell",Voice::Utug}:Cue{"m49_keep",Voice::Tsarev};
    default:return {};
    }
}

inline PosadkaOpenAir::Voice Actor(Voice Role)
{
    using Person=PosadkaOpenAir::Voice;
    switch (Role)
    {
    case Voice::Utug:return Person::Utug;
    case Voice::Anton:return Person::Anton;
    case Voice::Tsarev:case Voice::Playback:return Person::Tsarev;
    default:return Person::None;
    }
}
struct Line
{
    Cue Part;
    int StartMs;
    const char* Text;
};

inline bool Overlay(std::vector<int16_t>& Bed,const Line& L,const uint8_t* Data,size_t Bytes)
{
    const Concert::Line Live{{L.Part.Key,Actor(L.Part.Role)},L.StartMs,L.Text};
    if (L.Part.Role!=Voice::Playback) return Concert::Overlay(Bed,Live,Data,Bytes);
    // Повтор единственного дубля со сцены. Ограничиваем полосу телефона
    // до подмешивания в помещение, чтобы бумага и вытяжка звучали как прежде.
    if (!Concert::Valid(Data,Bytes)) return false;
    PosadkaCafe::WindowSound::Air Speaker;
    std::vector<uint8_t> Replay(Bytes);
    for (size_t I=0;I<Bytes;I+=2)
    {
        const int Bits=int(Data[I])+256*int(Data[I+1]);
        const double X=Speaker.Band(Bits<32768 ? Bits:Bits-65536,.073,.61);
        const auto Y=uint16_t(std::lround(1.52*X/(1.+std::abs(X)/12400.)));
        Replay[I]=uint8_t(Y);Replay[I+1]=uint8_t(Y>>8);
    }
    return Concert::Overlay(Bed,Live,Replay.data(),Replay.size());
}

template<class Loader>
inline std::vector<int16_t> Render(const Take& V,Loader Load)
{
    auto Bed=Foley::Sound(V);
    Take At=V;
    for (int I=0;I<int(Bed.size()/(Limit*96));++I)
    {
        const Cue C=Select(V,I);
        if (!C.Key) continue;
        At.T=I*(Limit*.001);
        if (At.Speaker()==C.Role) Load(Bed,Line{C,I*Limit,At.Line()});
    }
    return Bed;
}

std::vector<int16_t> Play(const Take& V);
}
