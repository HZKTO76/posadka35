#!/usr/bin/env bash
# From unreal/ after RestoreData. Build only in a fresh working directory.
# RENDER=1 adds the Cycles comparison. Requires Blender 4.3 or bpy.
set -euo pipefail
export PYTHONDONTWRITEBYTECODE=1 OPENBLAS_NUM_THREADS=1
mkdir -p Saved
out=$(mktemp -d Saved/Carry.XXXXXXXX)
echo "$out"
data="$out/Data"
python3 Content/Python/Kasper/KasperBake.py --carry --out "$out/Game" > "$out/bake.log"
python3 Tests/KasperOutfit.py "$out/Game" "$data"
cp "$out/Game/runtime/"kasper_{seated,carry}.pose Content/PosadkaData/runtime/hero.gait "$data/runtime/"
python3 Content/Python/Utug/UtugBake.py --out "$data" > "$out/utug.json"
python3 Tests/UtugSource.py "$data"
"${CXX:-c++}" -std=c++20 -O2 -Wall -Wextra -Wshadow -Werror -pedantic Tests/Carry.cpp -o "$out/read"
"$out/read" "$data/runtime" "$out/Poses"
python3 Tests/CarryContact.py "$data" "$out/Poses" --check | tee "$out/contacts.json"
python3 Tests/CarryFraming.py "$data" "$out/Poses" | tee "$out/framing.json"
if [[ ${RENDER:-0} == 1 ]]; then
    if [[ -n ${BPY:-} ]]; then
        "$BPY" Tests/CarryView.py "$data" "$out/Poses" "$out/Frames" --samples 22
    else
        blender -b --factory-startup --python-exit-code 1 -P Tests/CarryView.py -- \
            "$data" "$out/Poses" "$out/Frames" --samples 22
    fi
    python3 Tests/CarryBoard.py "$data" "$out/Poses" "$out/Frames"
fi
