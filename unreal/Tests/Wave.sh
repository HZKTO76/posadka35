#!/usr/bin/env bash
# Из unreal/. Сначала проверка поз, часов действия и шума, затем сквозной вход.
set -euo pipefail
out=${1:?bash Tests/Wave.sh Saved/Wave [PosadkaData] [utug] [--local]}
data=${2:-Content/PosadkaData}
utug=${3:-$data}
mkdir -p "$out/scene" "$out/audio"
flags=(-std=c++20 -pipe -O1 -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG -ISource/Posadka35)
for test in RushPose RushStride RushGesture RushTiming VaultStep VaultReaction SurfPose WaveLens WaveSound WaveWater WaveExport; do
    "${CXX:-c++}" "${flags[@]}" "Tests/$test.cpp" -o "$out/$test"
done
"$out/RushPose" "$data" "$utug" > "$out/rush-pose.csv"
"$out/RushStride" "$data" "$utug" > "$out/rush-stride.csv"
"$out/RushGesture" "$data" "$utug" > "$out/rush-gesture.csv"
"$out/RushTiming" "$data" "$utug" > "$out/rush-timing.csv"
"$out/VaultStep" "$data" "$utug" > "$out/vault-step.csv"
"$out/VaultReaction" "$data" "$utug" > "$out/vault-reaction.csv"
"$out/SurfPose" "$data" "$utug" > "$out/surf-pose.csv"
"$out/WaveLens" "$data" "$utug" > "$out/wave-lens.csv"
"$out/WaveSound" "$out/audio" > "$out/wave-sound.csv"
"$out/WaveWater" > "$out/wave-water.csv"
for plan in 4 5 6 7; do
    "$out/WaveExport" "$data" "$utug" "$out/scene" "$plan" 1440 1 > "$out/end$plan.txt"
done
if [[ ${4:-} != --local ]]; then
    bash Tests/Cross.sh "$out" "$data" "$utug"
fi
