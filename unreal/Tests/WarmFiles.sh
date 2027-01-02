#!/usr/bin/env bash
# UE заменён файловым адаптером и очередью из ChapterAudio. Данные игры только для чтения.
set -euo pipefail
out=${1:?Saved/Warm}
mkdir -p "$out"
src=Source/Posadka35
{
    sed '/^namespace PosadkaChapterSpeech$/,$d' Tests/ChapterAudio.cpp
    echo '#include "TakesFiles.h"'
    sed '/^#include/d' "$src/PosadkaWarmLines.cpp"
    sed -n '/^void PlayChapterSignal(/,/^}/p; /^void APosadkaMode::\(StopWarmSound\|WarmSound\)(/,/^}/p' "$src/PosadkaChapterSound.cpp"
    cat Tests/WarmFiles.inl
} >"$out/WarmFiles.cpp"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -ITests \
    "$out/WarmFiles.cpp" "$src/PosadkaMaster.cpp" -o "$out/WarmFiles"
python3 -B - "$out/WarmFiles" "${2:-}" > "$out/warm-files.csv" <<'PY'
import json, pathlib, subprocess, sys, tempfile
exe = pathlib.Path(sys.argv[1]).resolve()
sheet = pathlib.Path('Docs/Handoff/NightTake/lines37_reel.json')
rows = json.loads(sheet.read_text(encoding='utf-8'))
with tempfile.TemporaryDirectory() as root:
    folder = pathlib.Path(root)/'PosadkaStory/Voices/37'
    folder.mkdir(parents=True)
    for i, row in enumerate(rows):
        (folder/(row['key']+'.pcm')).write_bytes(bytes([i, 3])*24*row['limit_ms'])
    subprocess.run([exe, root, 'synthetic'], check=True)
    (folder/'m37_reel_crust.pcm').write_bytes(b'\x01'*4801)
    (folder/'m37_reel_oven.pcm').write_bytes(b'\x00'*4800)
    (folder/'m37_reel_think.pcm').unlink()
    subprocess.run([exe, root, 'damaged'], check=True)
if sys.argv[2]:
    subprocess.run([exe, sys.argv[2], 'recorded'], check=True)
PY
