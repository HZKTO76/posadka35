// №93. Одна команда на трёхсекундное окно. Рома и Дюша на связи,
// Царёв и Утюг говорят рядом с камерой. Чистые PCM16 LE моно 24 кГц.
#pragma once
#include "PosadkaBogSound.h"
#include "PosadkaStaySound.h"
#include "PosadkaTapeSound.h"
#include "PosadkaSummitRun.h"
#include "PosadkaSummitSound.h"
#include "PosadkaDiscSound.h"
#include "PosadkaCrossSound.h"
#include "PosadkaStairsSound.h"
#include "PosadkaWaveSound.h"
#include "PosadkaApartSound.h"
#include "PosadkaTwoYearsSound.h"
#include "PosadkaLegacySound.h"
#include "PosadkaShoreSound.h"
#include "PosadkaOpenAirLines.h"

namespace PosadkaSummit::Dialogue
{
struct Slot {Line Part;int StartMs;};

inline constexpr const char* Name(int I)
{
    return I==0 ? "Tsarev":I==1 ? "Utug":I==2 ? "Dyusha":I==3 ? "Roma":I==4 ? "Gosha":I==5 ? "Vitya":"";
}

inline PosadkaConvoy::Dialogue::Line Mic(const Line& L,int At)
{
    return {{},L.Key,Name(L.Actor),L.Text,At,LimitMs,
        L.Actor==0 ? 70:L.Actor==1 ? 56:60,L.Actor==1 ? 70:L.Actor==0 ? 56:60};
}

inline bool Overlay(std::vector<int16_t>& Bed,const Slot& S,const uint8_t* Data,size_t Bytes)
{
    const auto& L=S.Part;
    if (!L.Key || !*L.Key || !*Name(L.Actor) || S.StartMs<0 || S.StartMs%3000 ||
        (size_t(S.StartMs)+LimitMs)*96>Bed.size()) return false;
    const auto Speaker=Mic(L,S.StartMs);
    if (L.Actor==2 || L.Actor==3 || L.Actor==5)
        return PosadkaOpenAir::Dialogue::Transmit(Bed,Speaker,Data,Bytes,PosadkaOpenAir::Dialogue::Link::HandsFree);
    return PosadkaOpenAir::Dialogue::Valid(Data,Bytes,LimitMs) &&
        PosadkaConvoy::Dialogue::Mix(Bed,Speaker,Data,Bytes);
}

template<class Loader>
inline std::vector<int16_t> Render(const Take& V,Loader Load)
{
    if (V.AtShore()) return PosadkaShore::Foley::Sound(V.Cue());
    if (V.Now==Phase::Legacy) return PosadkaLegacy::Foley::Sound(V.Cue());
    if (V.Now==Phase::Years) return PosadkaTwoYears::Foley::Sound(V.Cue());
    if (V.Now==Phase::Apart) return PosadkaApart::Foley::Sound(V.Cue());
    if (V.Now==Phase::Wave) return PosadkaWave::Foley::Sound(V.Cue());
    if (V.Now==Phase::Order || V.Now==Phase::Departure) return PosadkaStay::Foley::Sound(V.Cue());
    if (V.Now==Phase::Tape) return PosadkaTape::Foley::Sound(V.Cue());
    if (V.Now==Phase::Bog) return PosadkaBog::Foley::Sound(V.Cue());
    if (V.Now==Phase::Stairs) return PosadkaStairs::Foley::Sound(V.Cue());
    auto Bed=V.LastScene() ? PosadkaCross::Foley::Sound(V.Cue()):
        V.Interior() ? PosadkaDisc::Foley::Sound(V.Cue()):Foley::Sound(V.Cue());
    for (int I=0;I<int(Bed.size()/(3000*96));++I)
    {
        const auto& L=Lines[V.Phrase(I)];
        if (L.Actor>=0) Load(Bed,L,I*3000);
    }
    return Bed;
}

std::vector<int16_t> Play(const Take& V);
}
