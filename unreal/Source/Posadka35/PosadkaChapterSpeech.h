// Главы 41–46. Подмешиваем речь в ту же очередь, что и шумы сцены.
// Стоп, повтор, переход и пауза действуют на один и тот же буфер.
#pragma once
#include "PosadkaChapterCues.h"
#include "PosadkaOpenAirLines.h"
#include <string_view>
#include <utility>

namespace PosadkaChapterSpeech
{
using PosadkaChapterCues::Cue;
using Stereo=std::vector<int16_t>;

inline bool Overlay(Stereo& Bed,const Cue& L,const uint8_t* Data,size_t Bytes)
{
    if (!L.Key || !L.Speaker || L.StartMs<0 || L.LimitMs>3500) return false;
    const std::string_view Role=L.Speaker;
    // Узкая панорама диалога. Сохраняем пространство для сигналов QTE.
    const int Left=Role=="Utug" ? 53:58;
    const int Right=Role=="Tsarev" ? 53:58;
    const PosadkaConvoy::Dialogue::Line Part{{},L.Key,L.Speaker,L.Text,L.StartMs,L.LimitMs,Left,Right};
    // В ДК Маму слышно с громкой связи, Халифакса со сцены — с записи.
    // В фойе он говорит сам, у калитки голос Мамы тоже остаётся живым.
    using PosadkaOpenAir::Dialogue::Link;
    const std::string_view Key=L.Key;
    if (L.Chapter==41 && (Key=="m41_phone_private" || Key=="m41_phone_stage"))
        return PosadkaOpenAir::Dialogue::Transmit(Bed,Part,Data,Bytes,Link::HandsFree);
    // Один носитель в №43, журнале, у ворот и на переезде. Обсуждение
    // монтажа и ответ Вайпера у ворот идут живьём даже поверх улик.
    if ((L.Chapter==41 && Key=="m41_recorded") ||
        (L.Chapter==43 && (Key=="m43_protection" || Key=="m43_paid")))
        return PosadkaOpenAir::Dialogue::Transmit(Bed,Part,Data,Bytes,Link::Playback);
    return PosadkaOpenAir::Dialogue::Valid(Data,Bytes,L.LimitMs) &&
        PosadkaConvoy::Dialogue::Mix(Bed,Part,Data,Bytes);
}

bool Read(Stereo& Bed,const Cue& L);

template<class Take>
Stereo Play(Stereo Bed,const Take& V)
{
    for (const auto& L:PosadkaChapterCues::Lines(V)) Read(Bed,L);
    return Bed;
}

// Из журнала запускается только запись из-за стены, без реплик монтажёров.
// В сцене №43 во время выбора копии герои сами обсуждают свой монтаж.
inline Stereo Wall(Stereo Bed,const PosadkaWall::Take& Session,PosadkaWall::Event E)
{
    if (Session.Active()) return Play(std::move(Bed),Session);
    if (E!=PosadkaWall::Event::Full && E!=PosadkaWall::Event::Edit) return Bed;
    PosadkaLatch::Take Tape;
    Tape.Now=PosadkaLatch::Phase::Replay;
    Tape.Edited=E==PosadkaWall::Event::Edit;
    return Play(std::move(Bed),Tape);
}
}
