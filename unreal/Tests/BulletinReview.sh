#!/usr/bin/env bash
# Из unreal/. Последовательно проверяет предыдущие главы и ветки до развязки.
set -euo pipefail
data=${1:?PosadkaData}
out=${2:?Saved/Bulletin}
utug=${3:-$data}
w="$out/bulletin"
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG -ISource/Posadka35)
CLIPS=0 bash Tests/StarletReview.sh "$data" "$out" "$utug"
cp "$out/river/base/chapters/bulletin-runs.csv" "$w/"
cp "$out/starlet/starlet-choices.csv" "$w/bulletin-paths.csv"
bash Tests/BulletinSound.sh "$w"
bash Tests/BulletinWorld.sh "$w"
for name in BulletinCafe BulletinCast BulletinHud; do
    "${cc[@]}" "Tests/$name.cpp" -o "$w/$name"
done
"$w/BulletinCast" "$data" "$utug" > "$w/bulletin-cast.csv"
"$w/BulletinHud"
args=()
if [[ ${CLIPS:-0} == 1 ]]; then
    args=("$w")
    "$w/BulletinCast" "$data" "$utug" "$w" -1
    python3 Tests/BulletinTrack.py "$w/BulletinSound" "$w/mix.wav"
fi
"$w/BulletinCafe" "${args[@]}" > "$w/bulletin-cafe.csv"
