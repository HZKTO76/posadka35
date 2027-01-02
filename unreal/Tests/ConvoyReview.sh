#!/usr/bin/env bash
# Из unreal/. Повторяет главы, старое шасси №22, игровую поездку №47 и поток.
set -euo pipefail
data=${1:?PosadkaData}
w=${2:?Saved/Convoy}
a=Source/Posadka35
mkdir -p "$w"
read -ra flags <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${flags[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$a" -I"$w")
python3 -B Tests/TestElevenTakes.py
python3 -B Tests/TestVoiceDelivery.py
python3 -B Tests/VoiceDelivery.py
bash Tests/Chapters.sh "$w/book"
cp "$w/book/convoy-runs.csv" "$w/"
sed '/^#include/d' "$a/PosadkaChapterSound.cpp" > "$w/ChapterAudio.inl"
"${cc[@]}" Tests/ChapterAudio.cpp "$a/PosadkaMaster.cpp" -o "$w/Audio"
"$w/Audio"
bash Tests/WestWorld.sh "$w"
"${cc[@]}" Tests/MedicVan.cpp -o "$w/Medic"
"$w/Medic" > "$w/medic.csv"
bash Tests/DawnDirections.sh "$w" Convoy
sed '/^enum class EKeys/,$d' Tests/WestWorld.cpp > "$w/ConvoyObjects.inl"
sed '/^#include/d' "$a/PosadkaConvoyWorld.cpp" > "$w/ConvoyWorld.inl"
for name in ConvoyMotion ConvoyWorld ConvoyTraffic ConvoyVoices SoundcheckVan SoundcheckSound SoundcheckPaths TrafficGround Traffic; do
    "${cc[@]}" "Tests/$name.cpp" -o "$w/$name"
done
"$w/ConvoyMotion"
python3 - "$data/runtime/world.json" <<'PY' | "$w/Traffic" "$data/runtime/traffic.bin"
import json, math, sys
from pathlib import Path
starts = json.loads(Path(sys.argv[1]).read_text(encoding="utf-8"))["starts"]
assert len(starts) == 5
for item in starts:
    x, y = item["position"][:2]
    print(x * .01, y * .01, math.radians(item["yaw"]))
PY
"$w/ConvoyTraffic" "$data/runtime/traffic.bin" > "$w/convoy-traffic.csv"
"$w/ConvoyTraffic" "$data/runtime/traffic.bin" --sweep > "$w/convoy-sweep.csv"
"$w/ConvoyVoices" "$w/convoy-sheet.json" "$w/lines47.json" > "$w/convoy-voices.csv"
cmp "$w/lines47.json" Docs/Handoff/Convoy/lines47.json
python3 -B Tests/ElevenTakes.py --sheet "$w/convoy-sheet.json" --out Content/PosadkaStory/Voices/47
"$w/SoundcheckPaths" > "$w/convoy-paths.csv"
"$w/SoundcheckSound" > "$w/convoy-sound.csv"
python3 -B Tests/SoundcheckRoad.py "$data" "$w" --ground "$w/TrafficGround"
if [[ ${CLIPS:-0} == 1 ]]; then
    "$w/SoundcheckVan" "$w/tour" > "$w/van.csv"
    "$w/SoundcheckVan" "$w/base" --medic
    "$w/ConvoyWorld" "$w" > "$w/convoy-world.csv"
    "${BPY:-python3}" -B Tests/ConvoyView.py "$data" "$w/base" 8 0 1
    "${BPY:-python3}" -B Tests/ConvoyView.py "$data" "$w/tour" 8
    "${BPY:-python3}" -B Tests/ConvoyView.py "$data" "$w/tour" 5 --sequence
    python3 -B Tests/ConvoyClip.py "$w"
else
    "$w/SoundcheckVan" > "$w/van.csv"
    "$w/ConvoyWorld" > "$w/convoy-world.csv"
fi
