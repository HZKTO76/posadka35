// №92. Монофонические исходники 24 кГц. Один дубль на паузу,
// для уличной сцены сигнал остаётся сухим.
#pragma once
#include "PosadkaTermsRun.h"
#include "PosadkaTermsSound.h"
#include "PosadkaConvoyLines.h"

namespace PosadkaTerms::Dialogue
{
inline const char* Name(int I){return I==0 ? "Tsarev":I==1 ? "Utug":"Vitya";}

inline bool Overlay(std::vector<int16_t>& Bed,const Line& L,int Offset,const uint8_t* Data,size_t Bytes)
{
    if (!L.Key || !*L.Key || L.Actor<0 || L.Actor>2) return false;
    const PosadkaConvoy::Dialogue::Line Mic{{},L.Key,Name(L.Actor),L.Text,Offset,L.Limit,
        L.Actor==1 ? 69:57,L.Actor==2 ? 70:61};
    return PosadkaConvoy::Dialogue::Mix(Bed,Mic,Data,Bytes);
}

// Возвращает длину очереди для отдельной фазы с паузой на стыке.
inline int Length(const Take& V)
{
    if (V.Now==Scene::Walk || V.Now==Scene::Result) return 7000;
    return V.Now==Scene::Offer || V.Now==Scene::Listen || V.Now==Scene::Reply ? V.Cue().Limit+240:0;
}
template<class Loader>
inline void Place(const Take& V,Loader Load)
{
    if (!Length(V)) return;
    auto State=V;
    const auto Add=[&](int Offset)
    {
        State.T=Offset*.001+.00001;
        const auto& L=State.Cue();
        if (L.Actor>=0) Load(L,Offset);
    };
    if (V.Now==Scene::Walk) Add(3650);
    else if (V.Now==Scene::Result)
    {
        if (V.Pick==1) {Add(0);Add(3500);}
        else {Add(1840);Add(4140);}
    }
    else Add(0);
}
template<class Loader>
inline std::vector<int16_t> Render(const Take& V,Loader Load)
{
    const int Ms=Length(V);
    if (!Ms) return {};
    const int Channel=V.Now==Scene::Walk ? 1:V.Now==Scene::Result ? 1+V.Pick:0;
    auto Bed=Foley::Sound(Channel);
    Bed.resize(96*Ms);
    bool Voiced=false;
    Place(V,[&](const Line& L,int At)
    {
        if (Load(Bed,L,At)) Voiced=true;
    });
    if (!Channel && !Voiced) Bed.clear();
    return Bed;
}
std::vector<int16_t> Play(const Take& V);
}
