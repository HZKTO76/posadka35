#!/usr/bin/env bash
# From unreal/, after RestoreData, Utug and Wardrobe. The first three
# paths can all point to Content/PosadkaData after a normal Prepare.ps1.
set -euo pipefail
data=${1:?Usage: EncoreReview.sh DATA UTUG WARDROBE OUT [r02.mp3]}
utug=$2
wear=$3
out=$4
song=${5:-Content/PosadkaStory/Music/r02.mp3}
mkdir -p "$out"
read -ra opts <<< "${FLAGS:--O2}"
for name in EncoreHead EncoreCape EncoreLens EncoreTrim EncoreFoley FirstFrame; do
    sources=("Tests/$name.cpp")
    if [[ "$name" == EncoreFoley ]]; then sources+=(Source/Posadka35/PosadkaMaster.cpp); fi
    "${CXX:-c++}" -std=c++20 -Wall -Wextra -Wshadow -Werror -pedantic "${opts[@]}" -UNDEBUG \
        "${sources[@]}" -o "$out/$name"
done
"$out/EncoreHead" "$utug/runtime/utug.rig" > "$out/Head.log"
"$out/EncoreCape" > "$out/Cape.log"
"$out/EncoreLens" "$data" "$utug" > "$out/Lens.csv"
"$out/EncoreTrim" "$data" "$utug" > "$out/Trim.csv"
"$out/EncoreFoley" --wav "$out" "$data/runtime/fx" "$song" > "$out/Audio.csv"
python3 -B Tests/FirstHud.py --check
bash Tests/FirstStage/run.sh "$out/stage"
cat "$out/Head.log" "$out/Cape.log" "$out/Trim.csv" "$out/Audio.csv"
if [[ ${RENDER:-0} == 1 || ${CLIP:-0} == 1 ]]; then
    "${CXX:-c++}" -std=c++20 -O2 Tests/BayDetails.cpp -o "$out/BayDetails"
    "$out/BayDetails" "$data/meshes/garage.p35" "$out/garage.p35"
    "$out/FirstFrame" "$data" "$utug" "$out/stills" "$wear" --encore 1.5 4.4 7.65 8.86 10.2 12.2 15.2
    "${BPY:-python3}" -B Tests/FirstView.py "$data" "$utug" "$out/garage.p35" "$out/stills" "$wear" \
        --scope --width 1248 --threads 5 --samples 12
    motion=()
    if [[ ${CLIP:-0} == 1 ]]; then
        "${BPY:-python3}" -B Tests/FirstView.py "$data" "$utug" "$out/garage.p35" "$out/motion" "$wear" \
            --scope --width 544 --threads 4 --samples 3 --encore-motion "$out/FirstFrame" --fps 15
        motion=(--motion "$out/motion")
    fi
    python3 -B Tests/EncoreBoard.py "$out/stills" "$out/bet.wav" "$out" "${motion[@]}"
fi
