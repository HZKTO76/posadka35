#!/usr/bin/env bash
# Из unreal/. Проверки без движка. Для повторного рендера задать CLIPS=1.
set -euo pipefail
data=${1:?PosadkaData}
out=${2:?Saved/Starlet}
utug=${3:-$data}
w="$out/starlet"
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG -ISource/Posadka35)
CLIPS=0 bash Tests/WestReview.sh "$data" "$out" "$utug"
cp "$out/river/base/chapters/starlet-runs.csv" "$w/"
bash Tests/StarletSound.sh "$w"
bash Tests/StarletWorld.sh "$w"
for name in StarletRoom Bronze StarletCast StarletChoices StarletMotion StarletMarks; do
    "${cc[@]}" "Tests/$name.cpp" -o "$w/$name"
done
"$w/StarletMotion" "$w/starlet-motion.csv"
"$w/StarletChoices" > "$w/starlet-choices.csv"
"$w/StarletCast" "$data" "$utug" > "$w/starlet-cast.csv"
args=()
if [[ ${CLIPS:-0} == 1 ]]; then
    args=("$w")
    "$w/StarletCast" "$data" "$utug" "$w" -1
fi
"$w/StarletMarks" "${args[@]}"
"$w/StarletRoom" "${args[@]}" > "$w/starlet-room.csv"
"$w/Bronze" "${args[@]}" > "$w/starlet-props.csv"
