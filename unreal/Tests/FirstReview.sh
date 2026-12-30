#!/usr/bin/env bash
# From unreal/ with prepared actor and outfit data. All three inputs can
# point at the same PosadkaData after Prepare.ps1. OUT must be a scratch folder.
set -euo pipefail
data=${1:?Usage: FirstReview.sh PosadkaData UtugData WardrobeData OUT}
utug=$2
wear=$3
out=$4
mkdir -p "$out"
read -ra opts <<< "${FLAGS:--O2}"
for name in FirstTake FirstDeck FirstFoley FirstPose FirstLens FirstFrame BoxKey KeyPose KeyLens; do
    "${CXX:-c++}" -std=c++20 -Wall -Wextra -Wshadow -Werror -pedantic "${opts[@]}" -UNDEBUG \
        "Tests/$name.cpp" -o "$out/$name"
done
"$out/FirstTake" > "$out/FirstTake.csv"
"$out/FirstTake" --lines > "$out/lines.tsv"
"$out/FirstTake" --key > "$out/SecondKey.csv"
"$out/FirstTake" --lines --hold > "$out/held.tsv"
"$out/BoxKey" > "$out/BoxKey.csv"
"$out/KeyPose" "$data" "$utug" "$wear" > "$out/KeyPose.csv"
"$out/KeyLens" "$data" "$utug" "$wear" "$out/key-rays.csv" > "$out/KeyLens.csv"
"$out/FirstDeck" > "$out/FirstDeck.csv"
"$out/FirstFoley" --wav "$out/FirstTake.wav" 0 "$data/runtime/fx" > "$out/FirstFoley.csv"
"$out/FirstFoley" --wav "$out/Late.wav" .72 "$data/runtime/fx" > "$out/Late.csv"
cmp "$out/FirstFoley.csv" "$out/Late.csv"
"$out/FirstFoley" --wav "$out/Held.wav" 0 "$data/runtime/fx" 1 > "$out/held-audio.csv"
"$out/FirstPose" "$data" "$utug" "$wear" > "$out/FirstPose.csv"
"$out/FirstLens" "$data" "$utug" "$wear" "$out/rays.csv" > "$out/FirstLens.csv"
"$out/FirstFrame" "$data" "$utug" "$out/stills" "$wear" 0.85 2.55 4.42 5.62 7.4 10.25 11.56
"$out/FirstFrame" "$data" "$utug" "$out/late" "$wear" --late 5.62
python3 -B Tests/FirstHud.py --check
bash Tests/FirstStage/run.sh "$out/stage"
if [[ ${RENDER:-0} == 1 || ${CLIP:-0} == 1 || ${KEY_CLIP:-0} == 1 ]]; then
    "${CXX:-c++}" -std=c++20 -O2 Tests/BayDetails.cpp -o "$out/BayDetails"
    "$out/BayDetails" "$data/meshes/garage.p35" "$out/garage.p35"
    view=("${BPY:-python3}" -B Tests/FirstView.py "$data" "$utug" "$out/garage.p35")
    if [[ ${RENDER:-0} == 1 ]]; then
        for dir in stills late; do
            "${view[@]}" "$out/$dir" "$wear" --width 896 --scope --samples 10
        done
        bash Tests/FirstBoard.sh "$out/stills" "$out/late" "$out"
    fi
    if [[ ${KEY_CLIP:-0} == 1 ]]; then
        # Last five seconds. Tsarev holds the ring for one second at contact.
        read -ra times <<< "$(python3 -c 'print(*[f"{(i+.5)/12:09.6f}" for i in range(96,156)])')"
        "$out/FirstFrame" "$data" "$utug" "$out/held" "$wear" --hold -1 "${times[@]}"
        "${view[@]}" "$out/held" "$wear" --width 640 --scope --samples 3
        python3 -B Tests/FirstClip.py "$out/held" "$out/held.tsv" "$out/Held.wav" --start 96
    fi
    if [[ ${CLIP:-0} == 1 ]]; then
        # 144 unique pose pairs take about 1.2 GiB uncompressed.
        read -ra times <<< "$(python3 -c 'print(*[f"{(i+.5)/12:09.6f}" for i in range(144)])')"
        "$out/FirstFrame" "$data" "$utug" "$out/clip" "$wear" "${times[@]}"
        "${view[@]}" "$out/clip" "$wear" --width 640 --scope --samples 3
        python3 -B Tests/FirstClip.py "$out/clip" "$out/lines.tsv" "$out/FirstTake.wav"
    fi
fi
