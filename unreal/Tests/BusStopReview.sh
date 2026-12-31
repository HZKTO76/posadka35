#!/usr/bin/env bash
# Из unreal/. Обычный прогон без редактора. CLIPS=1 добавляет ролик с оригинальными шумами и лист кадров.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/BusStop}
utug=${3:-$data}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
bash Tests/Chapters.sh "$w/check"
cp "$w/check/busstop-runs.csv" "$w/"
bash Tests/VoiceReview.sh "$w/voices"
for part in BusStop BankYard Advance; do
    bash Tests/DawnDirections.sh "$w" "$part" >"$w/dir-$part.log"
done
bash Tests/StarletWorld.sh "$w" --busstop
"$w/StarletWorld" --advance >"$w/advance-world.csv"
for part in Contract Studio; do
    "${cc[@]}" "Tests/${part}Paths.cpp" -o "$w/${part}Paths"
    "$w/${part}Paths" >"$w/${part}Paths.csv"
    cmp "$w/${part}Paths.csv" "Docs/Handoff/$part/${part,,}-paths.csv"
done
for part in Lines Sound Set Cast; do
    "${cc[@]}" "Tests/BusStop$part.cpp" -o "$w/BusStop$part"
done
"$w/BusStopLines" "$w/lines54.json" >"$w/busstop-lines.csv"
cmp "$w/busstop-lines.csv" Docs/Handoff/BusStop/busstop-lines.csv
cmp "$w/lines54.json" Docs/Handoff/BusStop/lines54.json
"$w/BusStopSound" >"$w/busstop-sound.csv"
"$w/BusStopSet" "$w/busstop-motion.csv" >"$w/busstop-set.csv"
"$w/BusStopCast" "$data" "$utug" >"$w/busstop-cast.csv"
bash Tests/FaceStage/run.sh "$data/runtime/hero.rig" "$utug/runtime/utug.rig" "$data/runtime/hero.gait" "$w/face" > "$w/face.log" 2>&1
tail -10 "$w/face.log"
if [[ ${CLIPS:-0} == 1 ]]; then
    q="$w/shots"
    mkdir -p "$q"
    "${cc[@]}" Tests/BusStopExport.cpp -o "$q/BusStopExport"
    # В ролике показан третий путь, его звук оставляем в busstop.s16.
    for plan in 1 2 4 5 3; do
        "$q/BusStopExport" "$data" "$utug" "$q" "$plan" -1 >"$q/plan$plan.csv"
    done
    export PYTHONPATH="${TOOLS:-../tools/unreal}${PYTHONPATH:+:$PYTHONPATH}"
    view=("${BPY:-python3}" Tests/StarletView.py "$data" "$q" "$utug" --width 576 --threads 4 --samples 4 --busstop)
    "${view[@]}" 4 --times 7.38
    cp "$q/t7.38.jpg" "$q/waiver.jpg"
    "${view[@]}" 3 --times .9 4.6 7.38 18.5 23.62
    "${view[@]}" 3 --sequence
    python3 -B Tests/BusStopClip.py "$q" "$w"
fi
echo 'BusStop OK'
