#!/usr/bin/env python3
"""Синхронизация предметного звука №25 и партии BulletinReview. Python 3 + C++20."""

from array import array
import os
from pathlib import Path
import shlex
import subprocess
import sys
import tempfile
import wave

RATE = 48000
STEP = RATE // 120
SECONDS = 25
FADE = 8 * RATE // 1000
TESTS = Path(__file__).resolve().parent

# Как в ChapterMode, подменяем только ввод, окружение и вывод звука.
# Момент запуска записывает оригинальный обработчик, включая A/D/H в Align.
DRIVER = r'''
#include "BulletinReview.h"
#include "PosadkaBulletinSound.h"
#include <cstdio>
#include <cassert>
enum class EKeys { One,Two,Three,E,H,A,D,I,G,F,F6,M,Tab,PageDown,BackSpace,R };
using FKey=EKeys;
namespace PosadkaLineup { constexpr int Torp=3; }
struct Vehicle {
    bool Overturned=false;
    const Vehicle& TyreState() const {return *this;}
};
bool IsValid(Vehicle* Car){return Car!=nullptr;}
struct Input {
    PosadkaBulletin::Command K;
    bool WasInputKeyJustPressed(FKey Key) const {
        switch (Key) {
        case EKeys::E:return K.Act;
        case EKeys::H:return K.Listen;
        case EKeys::One:return K.Pick==1;
        case EKeys::Two:return K.Pick==2;
        case EKeys::Three:return K.Pick==3;
        case EKeys::A:return K.Shift<0;
        case EKeys::D:return K.Shift>0;
        default:return false;
        }
    }
};
struct APosadkaMode {
    PosadkaChapters::Rehearsal Chapters;
    PosadkaBulletin::Take Broadcast;
    Vehicle Auto,*Car=&Auto;
    Input Keys,*Driver=&Keys;
    int Tick=0,Variant=PosadkaLineup::Torp;
    struct { int Stars=0; } Pursuit;
    bool ChapterRole() const {return true;}
    bool CanEnterBulletin() const {return true;}
    bool StartBulletin(){Broadcast=BulletinReview::Start();return true;}
    bool UpdateBulletin() const {return true;}
    void StopBulletin(){std::abort();}
    void StopBulletinSound(){std::abort();}
    void SaveChapters(){std::abort();}
    bool TickBulletin(float);
    void BulletinSound(PosadkaBulletin::Foley::Event Cue,int Offset=0) const {
        // Автоматический монтаж с T=0 завершает тик. Ввод случился в его начале.
        const int Edge=Tick+int(Broadcast.Clock>0. && Broadcast.T==0.);
        std::printf("%d %d %d\n",Edge,int(Cue),Offset);
    }
};
int main() {
    APosadkaMode M;
    M.Chapters.Book.Page=25;
    M.Keys.K.Act=true;
    assert(M.TickBulletin(1.f/120));
    auto& N=M.Broadcast;
    for (int I=0;I<25*120;++I) {
        M.Tick=I;
        M.Keys.K=BulletinReview::Keys(I);
        assert(M.TickBulletin(1.f/120));
    }
    const auto End=BulletinReview::AtTick(25*120);
    assert(N.Now==End.Now && N.Choice==End.Choice && N.Offset==End.Offset);
    assert(N.Ready() && N.Matched && N.Choice==3);
}
'''


def cues(folder):
    """Только небольшой временный исполняемый файл, без копий PCM на диске."""
    source = TESTS.parent / "Source" / "Posadka35"
    controller = (source / "PosadkaBulletinMode.cpp").read_text(encoding="utf-8")
    code = DRIVER + "\n" + "\n".join(
        line for line in controller.splitlines() if not line.startswith("#include")
    )
    with tempfile.TemporaryDirectory(dir=folder) as tmp:
        app = Path(tmp) / "timeline"
        command = shlex.split(os.environ.get("CXX", "c++"))
        command += ["-std=c++20", "-UNDEBUG", "-I", str(TESTS), "-I", str(source),
                    "-x", "c++", "-", "-o", str(app)]
        subprocess.run(command, input=code, text=True, check=True)
        events = subprocess.check_output([app], text=True)
    return [tuple(map(int, line.split())) for line in events.splitlines()]


def export(player, path, events=None, seconds=SECONDS):
    path.parent.mkdir(parents=True, exist_ok=True)
    if events is None:
        events = cues(path.parent)
    mix = array("h", [0]) * (seconds * RATE * 2)
    # PlayChapterSignal запускает новый сигнал сразу и за 8 мс гасит предыдущий.
    # Вне событий оставляем тишину, как в игре без фонового канала мира.
    for index, (tick, cue, offset) in enumerate(events):
        start = tick * STEP
        stop = events[index + 1][0] * STEP if index + 1 < len(events) else seconds * RATE
        assert 0 <= start < stop <= seconds * RATE
        command = [player, str(cue)]
        if offset is not None:
            command.append(str(offset))
        pcm = array("h", subprocess.check_output(command))
        if sys.byteorder != "little":
            pcm.byteswap()
        assert pcm and len(pcm) % 2 == 0
        length = min(len(pcm) // 2, seconds * RATE - start)
        total = min(length, stop - start + FADE)
        assert total >= FADE
        for i in range(2 * FADE):
            mix[start * 2 + i] += pcm[i]
        mix[(start + FADE) * 2:(start + total) * 2] = pcm[2 * FADE:total * 2]
        for frame in range(stop, start + total):
            gain = 1 - (frame - stop) / FADE
            for ch in (0, 1):
                j = 2 * frame + ch
                mix[j] = round(mix[j] * gain)
        print(f"{start / RATE:8.4f} s  event {cue}  offset {offset or 0:+d}", file=sys.stderr)
    peak = max(max(mix), -min(mix))
    assert len(mix) == seconds * RATE * 2 and 0 < peak < 32767
    if sys.byteorder != "little":
        mix.byteswap()
    with wave.open(str(path), "wb") as dest:
        dest.setparams((2, 2, RATE, 0, "NONE", "not compressed"))
        dest.writeframes(mix.tobytes())
    print(f"{path}: {seconds}s stereo {RATE}Hz PCM16 peak {peak}", file=sys.stderr)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit("Usage: python3 Tests/BulletinTrack.py /path/to/BulletinSound /path/to/mix.wav")
    export(Path(sys.argv[1]).resolve(), Path(sys.argv[2]))
