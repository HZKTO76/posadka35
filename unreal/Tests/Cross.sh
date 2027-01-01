#!/usr/bin/env bash
# Из unreal/. Проверка финального решения без UE и файлов профиля игрока.
set -euo pipefail
out=${1:?bash Tests/Cross.sh Saved/Cross [Content/PosadkaData] [utug]}
data=${2:-Content/PosadkaData}
utug=${3:-$data}
mkdir -p "$out"
flags=(-std=c++20 -pipe -O1 -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG -ISource/Posadka35)
for part in Bridge Tower Cordon Sound Pose; do
    "${CXX:-c++}" "${flags[@]}" "Tests/Cross$part.cpp" -o "$out/Cross$part"
done
"$out/CrossBridge" > "$out/cross-bridge.csv"
"$out/CrossTower" > "$out/cross-tower.csv"
"$out/CrossCordon" > "$out/cross-cordon.csv"
"$out/CrossSound" "$out/audio" > "$out/cross-sound.csv"
"$out/CrossPose" "$data" "$utug" > "$out/cross-pose.csv"
bash Tests/Chapters.sh "$out" --extract
"${CXX:-c++}" "${flags[@]}" -I"$out" Tests/ChapterMode.cpp -o "$out/ChapterMode"
profile=$(mktemp -d "$out/profile.XXXXXXXX")
"$out/ChapterMode" "$profile" --summit
cp "$profile"/{cross,cross-trip,summit,disc}.csv "$out/"
bash Tests/Summit.sh "$out" "$data" "$utug"
for plan in 5 6; do
    if [[ $plan == 5 ]]; then site=tower; else site=bridge; fi
    dir="$out/$site/scene"
    mkdir -p "$dir"
    cp "$out/scene/SummitExport" "$dir/"
    "$dir/SummitExport" "$data" "$utug" "$dir" "$plan" -1 > "$out/plan$plan.csv"
done
