#!/usr/bin/env bash
# Из unreal/. CLIPS=1 дополнительно требует локального r02, Pillow и ffmpeg.
set -euo pipefail
data=${1:?PosadkaData}
out=${2:?Saved/Familiar}
utug=${3:-$data}
w="$out/familiar"
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG -ISource/Posadka35)
CLIPS=0 bash Tests/FairReview.sh "$data" "$out" "$utug"
cp "$out/river/base/chapters"/familiar-{runs,call}.csv "$w/"
bash Tests/FamiliarDirections.sh "$w"
"${cc[@]}" Tests/FamiliarSound.cpp -o "$w/FamiliarSound"
"$w/FamiliarSound" > "$w/familiar-sound.csv"
"${cc[@]}" Tests/FamiliarPaths.cpp -o "$w/FamiliarPaths"
"$w/FamiliarPaths" > "$w/familiar-paths.csv"
"${cc[@]}" Tests/FamiliarCue.cpp Source/Posadka35/PosadkaMaster.cpp -o "$w/FamiliarCue"
"$w/FamiliarCue" > "$w/familiar-cue.txt"
python3 -B Tests/FamiliarRates.py "$w"
if [[ ${CLIPS:-0} == 1 ]]; then
    "${cc[@]}" Tests/FamiliarClip.cpp Source/Posadka35/PosadkaMaster.cpp -o "$w/FamiliarClip"
    "$w/FamiliarClip" "$w/familiar-call.csv" "$w/familiar.s16" | "$w/FamiliarDirections" --draw > "$w/commands.csv"
    python3 -B Tests/FamiliarClip.py "$w"
fi
