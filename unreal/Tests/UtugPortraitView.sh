#!/usr/bin/env bash
# Run in unreal/ after RestoreData. The two inputs are separate UtugBake outputs.
# SAMPLES=2 for a draft. BPY selects a Python interpreter with Blender 4.3.
set -euo pipefail
if [[ $# != 3 ]]; then
    echo "usage: bash Tests/UtugPortraitView.sh before-data after-data output" >&2
    exit 2
fi
export PYTHONDONTWRITEBYTECODE=1 OPENBLAS_NUM_THREADS=1
before=$1
after=$2
out=$3
samples=${SAMPLES:-20}
[[ $samples =~ ^[1-9][0-9]*$ ]] || { echo "Invalid SAMPLES" >&2; exit 2; }
mkdir -p "$out"
"${CXX:-c++}" -std=c++20 -O2 -Wall -Wextra -Wshadow -Werror -pedantic Tests/Hero.cpp -o "$out/Hero"

portrait() {
    local data=$1 target=$2
    mkdir -p "$target/runtime" "$target/hero"
    # Hero.cpp reads these fixed names. Both sets come from the witness.
    cp "$data/runtime/utug.rig" "$target/runtime/hero.rig"
    cp Content/PosadkaData/runtime/hero.gait "$target/runtime/"
    cp "$data/utug/"{body,body_n,face,face_n,face_r}.png "$target/hero/"
    "$out/Hero" "$target/runtime" --pose "$target/idle.bin" idle .23
    if [[ $target == "$out/Before" && -f $target/cameras.json ]] &&
       python3 Tests/UtugPortraitBoard.py --cached "$target" "$samples"; then
        echo "Reusing verified baseline"
        return
    fi
    local args=(-- "$target" "$target" "$target" --two-keys --views front angle side --samples "$samples")
    if [[ -n ${BPY:-} ]]; then
        "$BPY" Tests/PortraitPreview.py "${args[@]}"
    else
        blender -b --factory-startup --python-exit-code 1 -P Tests/PortraitPreview.py "${args[@]}"
    fi
}

portrait "$before" "$out/Before"
portrait "$after" "$out/After"
python3 Tests/UtugPortraitBoard.py "$out/Before" "$out/After" "$out/Pairs"
