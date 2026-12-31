// №50 «Рубеж». Все голоса необязательны. Вика говорит только через телефон.
#pragma once
#include "PosadkaWindowSound.h"
#include "PosadkaOpenAirLines.h"

namespace PosadkaWindow::Dialogue
{
namespace Concert=PosadkaOpenAir::Dialogue;
using Concert::Limit;
struct Cue
{
    const char* Key=nullptr;
    Voice Role=Voice::None;
};
inline const char* Actor(Voice Role)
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
    Cue Part;
    int StartMs;
    const char* Text;
};

inline Cue Select(const Take& V,int Slot)
{
    if (Slot<0 || Slot>=4) return {};
    switch (V.Now)
    {
    case Phase::Entry:
        if (!Slot) return {"m50_window",Voice::Vika};
        if (Slot==1) return {V.Deal==2 ? "m50_signature":V.Deal==3 ? "m50_public":"m50_read",Voice::Tsarev};
        if (Slot==2) return {V.Deal==2 ? "m50_sound":V.Deal==3 ? "m50_pair":"m50_other",Voice::Utug};
        return {V.Stamped ? "m50_stamp":"m50_compare",Voice::Tsarev};
    case Phase::Ticket:
        if (Slot>1) return {};
        if (Slot) return {"m50_fee",Voice::Utug};
        return {V.Deal==1 ? "m50_ticket14":V.Deal==2 ? "m50_ticket35":"m50_ticket71",Voice::Vika};
    case Phase::Wrong:
        if (Slot>1) return {};
        if (Slot) return {"m50_number",Voice::Utug};
        return {V.Row==2 ? "m50_sum":"m50_millions",Voice::Tsarev};
    case Phase::Proof:
        if (!Slot) return {"m50_amount",Voice::Tsarev};
        if (Slot==1) return {"m50_zeros",Voice::Utug};
        if (Slot==2) return {"m50_cartel",Voice::Vika};
        return {"m50_bank",Voice::Tsarev};
    case Phase::Answer:
        if (V.Pick<1 || V.Pick>3) return {};
        if (!Slot) return {V.Pick==1 ? "m50_seen":V.Pick==2 ? "m50_knew":"m50_air",Voice::Tsarev};
        if (Slot==1) return {V.Pick==1 ? "m50_ours":V.Pick==2 ? "m50_here":"m50_names",Voice::Utug};
        if (Slot==2) return {"m50_radio",Voice::Vika};
        return {V.Pick==3 ? "m50_live":"m50_disc",Voice::Tsarev};
    case Phase::Review:
        if (Slot>1 || V.Pick<1 || V.Pick>3) return {};
        if (!Slot) return {"m50_bring",Voice::Vika};
        return {V.Pick==1 ? "m50_go":V.Pick==2 ? "m50_later":"m50_call",Voice::Utug};
    default:return {};
    }
}

inline bool Overlay(std::vector<int16_t>& Bed,const Line& L,const uint8_t* Data,size_t Bytes)
{
    if (L.Part.Role==Voice::Tsarev || L.Part.Role==Voice::Utug)
    {
        using Person=PosadkaOpenAir::Voice;
        const auto Live=L.Part.Role==Voice::Tsarev ? Person::Tsarev:Person::Utug;
        const Concert::Line At{{L.Part.Key,Live},L.StartMs,L.Text};
        return Concert::Overlay(Bed,At,Data,Bytes);
    }
    if (L.Part.Role!=Voice::Vika || !L.Part.Key || L.StartMs<0 || L.StartMs%Limit ||
        size_t(L.StartMs)*96>=Bed.size() || !Concert::Valid(Data,Bytes)) return false;

    // Телефон лежит справа на столе. Полоса динамика и компрессия
    // применяются к входящему сигналу, шумы кафе остаются в стерео.
    PosadkaCafe::WindowSound::Air Speaker;
    std::vector<uint8_t> Handset(Bytes);
    for (size_t I=0;I<Bytes;I+=2)
    {
        const int Word=int(Data[I])+256*int(Data[I+1]);
        const double X=Speaker.Band(Word<32768 ? Word:Word-65536,.078,.62);
        const auto Y=uint16_t(std::lround(1.72*X/(1.+std::abs(X)/14100.)));
        Handset[I]=uint8_t(Y);Handset[I+1]=uint8_t(Y>>8);
    }
    const PosadkaConvoy::Dialogue::Line Call{{},L.Part.Key,"Vika",L.Text,L.StartMs,Limit,50,62};
    return PosadkaConvoy::Dialogue::Mix(Bed,Call,Handset.data(),Handset.size());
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
