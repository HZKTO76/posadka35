#!/usr/bin/env bash
# Из unreal/. Настоящие P35M, каталог колёс и C++ без запуска UE или сетевых запросов.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/BankYard}
mkdir -p "$w"/{road,set}
src=Source/Posadka35
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")

bash Tests/Chapters.sh "$w/check"
cp "$w/check/bankyard-runs.csv" "$w/"
bash Tests/VoiceReview.sh "$w/voices"
for part in BankYard Window Studio Advance; do bash Tests/DawnDirections.sh "$w" "$part" >/dev/null; done
bash Tests/BankYardWorld.sh "$w/set"
for part in Contract Studio; do
    "${cc[@]}" "Tests/${part}Paths.cpp" -o "$w/${part}Paths"
    "$w/${part}Paths" > "$w/${part}Paths.csv"
    cmp "$w/${part}Paths.csv" "Docs/Handoff/$part/${part,,}-paths.csv"
done
for part in Lines Sound Lift Set Drive; do
    "${cc[@]}" "Tests/BankYard$part.cpp" -o "$w/BankYard$part"
done
"$w/BankYardLines" > "$w/bankyard-lines.csv"
cmp "$w/bankyard-lines.csv" Docs/Handoff/BankYard/bankyard-lines.csv
"$w/BankYardSound" > "$w/bankyard-sound.csv"
node "${STYLE:-../tools/test/unreal-style.mjs}" "$w/BankYardLift" "$data" "$data/runtime/stance.bin" > "$w/bankyard-lift.csv"
"${cc[@]}" Tests/TrafficGround.cpp -o "$w/road/ground"
python3 -B Tests/BankYardRoad.py "$data" "$w/road" --ground "$w/road/ground"
cmp "$w/road/PosadkaBankYardRoad.h" "$src/PosadkaBankYardRoad.h"
"$w/BankYardDrive" "$w/road" > "$w/bankyard-drive.csv"
"$w/BankYardSet" "$w/road/repair-grid.csv" "$w/set/Works.p35" > "$w/set/bankyard-set.csv"
python3 -B Tests/BankYardMap.py "$data" "$w/road"
if [[ ${CLIPS:-0} == 1 ]]; then
    PYTHONPATH="${TOOLS:-../tools/unreal}${PYTHONPATH:+:$PYTHONPATH}" "${BPY:-python3}" Tests/BankYardWorldView.py "$data" "$w/set"
fi
echo 'BankYard OK'
