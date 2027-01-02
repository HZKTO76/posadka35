#!/usr/bin/env bash
# Из unreal/. Автономные проверки и экспорт сцены, вне UE.
set -euo pipefail
data=${1:?PosadkaData}
out=${2:?Saved/Letter}
utug=${3:-$data}
cast=${4:-$data}
w="$out/letter"
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG -ISource/Posadka35)
CLIPS=0 bash Tests/DuetReview.sh "$data" "$out" "$utug" "$cast"
cp "$out/starlet/letter-world.csv" "$out/river/base/chapters/letter-runs.csv" "$w/"
python3 -B Tests/LetterRoad.py "$data" "$w" --ground "$out/river/base/TrafficGround"
bash Tests/DawnDirections.sh "$w" Letter
for name in Set Sound Cast Focus Paths; do
    args=()
    if [[ $name == Cast || $name == Focus ]]; then args=("$data" "$utug"); fi
    "${cc[@]}" "Tests/Letter$name.cpp" -o "$w/Letter$name"
    "$w/Letter$name" "${args[@]}" > "$w/letter-${name,,}.csv"
done
"${cc[@]}" Tests/UtugBowTie.cpp -o "$w/UtugBowTie"
"$w/UtugBowTie" "$data" "$utug" > "$w/bow.csv"
"${cc[@]}" Tests/DuetVoice.cpp Source/Posadka35/PosadkaMaster.cpp -o "$w/DuetVoice"
"$w/DuetVoice"
if [[ -d Content/PosadkaStory/Voices/41 && -d Content/PosadkaStory/Voices/42 ]]; then
    "$w/DuetVoice" Content/PosadkaStory/Voices "$w/read.s16"
fi
python3 -B Tests/LetterRates.py "$w"
if [[ ${CLIPS:-0} == 1 ]]; then
    "${cc[@]}" Tests/LetterExport.cpp -o "$w/LetterExport"
    "$w/LetterExport" "$data" "$utug" "$w" 4 -1 > "$w/letter-cuts.csv"
    view=("${BPY:-python3}" Tests/StarletView.py "$data" "$w" "$utug" --width 576 --threads 4 --samples 3)
    "${view[@]}" --letter 4 --sequence
    python3 -B Tests/LetterClip.py "$w"
fi
