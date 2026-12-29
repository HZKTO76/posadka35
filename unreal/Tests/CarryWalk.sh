#!/usr/bin/env bash
# From unreal/ after RestoreData. About 1.6 GB in a new Saved/ directory.
# RENDER=1 adds the fixed-camera comparison and a silent clip via ffmpeg.
set -euo pipefail
export PYTHONDONTWRITEBYTECODE=1 OPENBLAS_NUM_THREADS=1
mkdir -p Saved
out=$(mktemp -d Saved/CarryWalk.XXXXXXXX)
echo "$out"
RENDER=0 bash Tests/Carry.sh > "$out/static.log"
base=$(head -n 1 "$out/static.log")
data="$base/Data"
poses="$base/Poses"
"${CXX:-c++}" -std=c++20 -O2 -Wall -Wextra -Wshadow -Werror -pedantic Tests/CarryWalk.cpp -o "$out/walk"
"$out/walk" "$data/runtime" "$out" --frames
python3 Tests/CarryWalkCheck.py "$data" "$poses" "$out" > "$out/contacts.json"
python3 Tests/CarryWalkFraming.py "$data" "$poses" "$out/walk.csv" > "$out/framing.json"
python3 Tests/CarryWalkSweep.py "$data" "$out/frames" --reference "$poses/after-utug.bin" \
    --csv "$out/sweep.csv" --check-suit | tee "$out/sweep.json"
python3 Tests/CarryWalkDense.py "$data" "$poses" "$out" | tee "$out/dense.json"
bash Tests/CarryStage/run.sh "$base" "$out/Stage"
if [[ ${RENDER:-0} == 1 ]]; then
    run_cycles() {
        if [[ -n ${BPY:-} ]]; then
            "$BPY" "$@"
        else
            blender -b --factory-startup --python-exit-code 1 -P "$1" -- "${@:2}"
        fi
    }
    run_cycles Tests/CarryWalkView.py "$data" "$out/stills" "$out/Boards" --samples 18
    python3 Tests/CarryWalkBoard.py "$data" "$out/stills" "$out/Boards"
    run_cycles Tests/CarryWalkClip.py "$data" "$out/frames" "$out/Clip" "$out/Walk.mp4"
fi
