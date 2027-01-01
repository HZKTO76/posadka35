#!/usr/bin/env bash
# From unreal/ after Prepare. Put results in a fresh directory outside Content.
set -euo pipefail
out=${1:?bash Tests/ActingBeats.sh OUT [DATA UTUG WEAR VOICES]}
data=${2:-Content/PosadkaData}
utug=${3:-$data}
wear=${4:-$data}
voices=${5:-Content/PosadkaStory/Voices/Keys}
src=Source/Posadka35
mkdir -p "$out"
build() {
    "${CXX:-c++}" -std=c++20 -pipe -O2 -UNDEBUG -Wall -Wextra -Werror -Wshadow -pedantic \
        -I"$src" "Tests/$1.cpp" -o "$out/$1"
}
python3 -B Tests/EncoreSpeech.py "$voices"
build EncoreVoice
"$out/EncoreVoice" "$voices" kept "$out/kept.raw" > "$out/kept.csv"
"$out/EncoreVoice" "$voices" broken > "$out/broken.csv"
build EncoreActing
"$out/EncoreActing" "$data/runtime/hero.gait" "$utug/runtime/utug.rig" "$voices" > "$out/Acting-live.csv"
build GatePose
"$out/GatePose" "$data" "$utug" "$wear" > "$out/Gate-after.csv"
bash Tests/FirstStage/run.sh "$out/first"
bash Tests/GateStage.sh "$out/gate"
bash Tests/FaceStage/run.sh "$data/runtime/hero.rig" "$utug/runtime/utug.rig" \
    "$data/runtime/hero.gait" "$out/face" "$wear"
if [[ ${MESH:-1} == 1 ]]; then
    for test in FingerMotion FingerContact; do
        build "$test"
        "$out/$test" "$data" "$utug" "$wear" > "$out/$test.csv"
    done
    build EncoreReach
    "$out/EncoreReach" "$data" "$utug" "$wear" > "$out/All-live.csv"
    "$out/EncoreReach" "$data" "$utug" "$wear" --solo > "$out/All-solo.csv"
    build LipMotion
    "$out/LipMotion" "$utug/runtime/utug.rig" "$data/runtime/hero.rig" > "$out/LipMotion.csv"
fi
