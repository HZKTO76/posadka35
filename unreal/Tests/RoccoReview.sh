#!/usr/bin/env bash
# Из unreal/. FOCUSED=1 пропускает прогон других глав, FRAMES=1 или CLIP=1 добавляет рендеры.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/Rocco}
utug=${3:-$data}
src=Source/Posadka35
mkdir -p "$w"
read -ra opts <<< "${FLAGS:--O2}"
cc=("${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -I"$w")
if [[ ${FOCUSED:-0} == 1 ]]; then
    bash Tests/Chapters.sh "$w" --extract
    "${cc[@]}" -O0 Tests/ChapterMode.cpp -o "$w/ChapterMode"
    profile=$(mktemp -d "$w/profile.XXXXXXXX")
    "$w/ChapterMode" "$profile" --rocco
    cp "$profile/rocco-runs.csv" "$w/"
else
    bash Tests/Chapters.sh "$w/chapters"
    cp "$w/chapters/rocco-runs.csv" "$w/"
    python3 -B Tests/VoiceDelivery.py --through 63 --require-all > "$w/closed.csv"
    python3 -B Tests/VoiceDelivery.py --check-duplicates > "$w/checked.csv"
    bash Tests/VoiceReview.sh "$w/voices"
fi
bash Tests/StarletWorld.sh "$w" --rocco
bash Tests/DawnDirections.sh "$w" Rocco
python3 -B Tests/RoccoRoad.py "$data" "$w"
for part in Lines Sound Dog Rig Continuity Paws; do
    "${cc[@]}" "Tests/Rocco$part.cpp" -o "$w/Rocco$part"
done
"$w/RoccoLines" "$w/lines87.json" > "$w/rocco-lines.csv"
"$w/RoccoSound" > "$w/rocco-sound.csv"
"$w/RoccoSound" --peaks > "$w/rocco-peaks.csv"
"$w/RoccoDog"
"$w/RoccoContinuity" > "$w/rocco-continuity.csv"
"$w/RoccoPaws" > "$w/rocco-paws.csv"
"$w/RoccoRig" "$data" "$utug" > "$w/rocco-rig.csv"
for file in rocco-lines.csv lines87.json; do cmp "$w/$file" "Docs/Handoff/Rocco/$file"; done
bash Tests/ChapterUnity.sh
if [[ ${FRAMES:-0} == 1 || ${CLIP:-0} == 1 ]]; then
    d="$w/scene"
    mkdir -p "$d"
    "${cc[@]}" Tests/RoccoExport.cpp -o "$d/RoccoExport"
    for plan in 29 5 7 30; do
        mesh=-2
        if [[ $plan == 29 ]]; then mesh=-1; fi
        "$d/RoccoExport" "$data" "$utug" "$d" "$plan" "$mesh" > "$d/plan$plan.csv"
    done
    render=("${BPY:-python3}" Tests/StarletView.py "$data" "$d" "$utug" --threads 4 --samples 3)
    "${render[@]}" --rocco 29 --width 490 --times 1.01 4.01 7.01 10.02 13.04 16.64 18.82 21.32 23.16 24.54 26.91 30.21 31.63 33.67 39.41
    "${render[@]}" --rocco 5 --width 490 --times 21.33 30.22 31.64 33.68 36.44 39.99
    "${render[@]}" --rocco 30 --width 490 --times 30.23 31.65 36.45
    bash Tests/RoccoCompare.sh "$data" "$w" "$utug" "$d"
    if [[ ${CLIP:-0} == 1 ]]; then
        "${cc[@]}" Tests/RoccoClip.cpp -o "$d/RoccoClip"
        "$d/RoccoClip" > "$d/rocco.s16"
        "${render[@]}" --rocco 29 --width 480 --times $(python3 -c 'print(*(20+i/10 for i in range(120)))')
        bash Tests/RoccoClip.sh "$d" "$w/Rocco.mp4"
    fi
fi
