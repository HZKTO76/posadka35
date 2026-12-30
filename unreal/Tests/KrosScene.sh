#!/usr/bin/env bash
# From unreal/ after RestoreData and Tests/Carry.sh. RENDER=1 requires bpy 4.3.
set -euo pipefail
if [[ $# -ne 2 || -z $1 || -z $2 ]]; then
    echo "Usage: bash Tests/KrosScene.sh <Carry.sh results> <output directory>" >&2
    exit 2
fi
cast=$1
out=$2
mkdir -p "$out/pair"
export PYTHONDONTWRITEBYTECODE=1 OPENBLAS_NUM_THREADS=1
read -ra flags <<< "${FLAGS:--O2}"
for test in Story StoryCue StoryLines StoryLens StoryBrake StoryTraffic KrosCue CarryWalk KrosClip; do
    "${CXX:-c++}" -pipe -std=c++20 -Wall -Wextra -Wshadow -Werror -pedantic "${flags[@]}" -UNDEBUG \
        "Tests/$test.cpp" -o "$out/$test"
done
"$out/Story" | tee "$out/routes.txt"
"$out/Story" --points | python3 Tests/StoryWorld.py "${WORLD:-Content/PosadkaData/runtime/world.json}" > "$out/roads.csv"
"$out/StoryLines" | tee "$out/lines.txt"
"$out/StoryCue"
"$out/StoryLens" > "$out/lens.csv"
"$out/StoryBrake" > "$out/brake.csv"
"$out/StoryTraffic"
"$out/KrosCue" > "$out/cue.csv"
"$out/CarryWalk" "$cast/Data/runtime" "$out/pair" --cue | tee "$out/pair/beats.csv"
bash Tests/CarryStage/run.sh "$cast" "$out/route"
bash Tests/CarryActing.sh "$cast" "$out/acting" 8.96 > "$out/acting.log"
python3 Tests/CarryContact.py "$cast/Data" "$out/acting/after" --check > "$out/contact.json"
python3 - "$out" <<'PY'
import csv
from pathlib import Path
import sys

out = Path(sys.argv[1])
for name, count, key, omit in [
        ('cue.csv', 1440, ('hero','input','frame30'), ('hz',)),
        ('acting/acting.csv', 225, ('time',), ('hz','frame'))]:
    frames = {}
    with (out/name).open(newline='') as f:
        for row in csv.DictReader(f):
            common = tuple(row[k] for k in key)
            sample = tuple(v for k,v in row.items() if k not in omit)
            rates = frames.setdefault(common,{})
            if row['hz'] in rates:
                raise ValueError((name, 'duplicate', common))
            rates[row['hz']] = sample
    if len(frames)!=count:
        raise ValueError((name, len(frames)))
    for point, rates in frames.items():
        if set(rates)!={'30','60','120'} or len(set(rates.values()))!=1:
            raise ValueError((name, point, rates))
    print(name, count, 'common samples at 30, 60 and 120 Hz')
PY

if [[ ${RENDER:-0} == 1 ]]; then
    py=${BLENDER_PYTHON:-python3}
    "$py" Tests/KrosBoard.py render "$cast/Data" "$out/pair"
    for key in before after; do
        "$py" Tests/CarryView.py "$cast/Data" "$out/acting/$key" "$out/faces/$key" \
            --states after --views faces --samples 24
    done
    python3 Tests/KrosBoard.py compare "$out/pair" "$out/acting" "$out/faces" "$out"
    "$py" Tests/KrosClip.py "$cast/Data" "$out/KrosClip" "$out/movie" --fps 12 --samples 4
fi
