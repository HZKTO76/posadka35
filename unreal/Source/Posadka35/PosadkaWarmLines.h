// №37. В кадре говорят Царёв и Утюг. Отдельной реплики из трубки нет.
#pragma once
#include "PosadkaWarmSound.h"
#include "PosadkaOpenAirLines.h"

namespace PosadkaWarm::Dialogue
{
using Stereo=std::vector<int16_t>;
inline bool Overlay(Stereo& Bed,const Line& L,const uint8_t* Data,size_t Bytes)
{
    if (!L.Key || !*L.Key || (L.Role!=Voice::Tsarev && L.Role!=Voice::Utug) ||
        L.StartMs<0 || L.LimitMs<100 || (size_t(L.StartMs)+L.LimitMs)*96>Bed.size() ||
        !PosadkaOpenAir::Dialogue::Valid(Data,Bytes,L.LimitMs)) return false;
    const bool Friend=L.Role==Voice::Utug;
    const PosadkaConvoy::Dialogue::Line Mic{{},L.Key,Friend ? "Utug":"Tsarev",L.Text,L.StartMs,L.LimitMs,
        Friend ? 53:58,Friend ? 58:53};
    return PosadkaConvoy::Dialogue::Mix(Bed,Mic,Data,Bytes);
}

// На распаковке загружаем каждый дубль независимо. Отсутствие ответа
// не заглушает вопрос, вентилятор или защёлку. В паузе у подбородка
// нет фона, поэтому без записи не создаём даже пустую звуковую волну.
template<class Loader>
inline Stereo Render(const Take& V,Event Cue,const PosadkaSound::Master* Song,Loader Load)
{
    if (V.Now==Phase::Edit) return {};
    auto Bed=Foley::Sound(Cue,Song);
    if (!V.Filming() || V.Sound()!=Cue) return Bed;
    if (Cue==Event::Ponder) Bed.resize(size_t(96000*Take::Duration(Phase::Ponder)));
    bool Heard=false;
    for (int Slot=0;const auto* L=Select(V.Now,V.Draft,Slot);++Slot)
        if (Load(Bed,*L)) Heard=true;
    if (Cue==Event::Ponder && !Heard) return {};
    return Bed;
}
Stereo Play(const Take& V,Event Cue,const PosadkaSound::Master* Song=nullptr);
}
