#!/usr/bin/env bash
# From unreal/. RENDER=1 adds the reference portraits with Blender 4.3 Cycles.
set -euo pipefail
export PYTHONDONTWRITEBYTECODE=1 OPENBLAS_NUM_THREADS=1
mkdir -p Saved
out=$(mktemp -d Saved/TwoKeys.XXXXXX)
echo "$out"
data=Content/PosadkaData
for test in Story StoryCue StoryLens StoryTraffic StoryBrake Utyug UtugSeam UtugButtons UtugSeamView; do
    "${CXX:-c++}" -std=c++20 -O2 -Werror -Wall -Wextra -Wshadow -pedantic "Tests/$test.cpp" -o "$out/$test"
done
"$out/Story"
"$out/Story" --points | python3 Tests/StoryWorld.py > "$out/roads.csv"
"$out/StoryCue"
"$out/StoryLens" "$@"
"$out/StoryTraffic"
"$out/StoryBrake" > "$out/brake.csv"
python3 Content/Python/Utug/UtugBake.py --out "$out/UtugData" > "$out/bake.json"
python3 Tests/UtugSource.py "$out/UtugData"
"$out/UtugSeam" "$data" "$out/UtugData" > "$out/trousers.csv"
"$out/UtugSeam" "$data" "$out/UtugData" --hem > "$out/hem.csv"
"$out/UtugButtons" "$data" "$out/UtugData" > "$out/buttons.csv"
python3 Tests/UtugHem.py "$out/UtugSeamView" "$data" "$out/UtugData" --strict > "$out/panels.csv"
python3 Tests/UtugEyesTest.py "$out/UtugData"
python3 Tests/UtugSkinTest.py "$out/UtugData" > "$out/skin.json"
# Optional SciPy sweep of the eyelids and free lash segments.
if [[ ${CHECK_BLINK:-0} == 1 ]]; then
    python3 Tests/UtugBlinkTest.py "$out/UtugData" > "$out/blink.json"
fi
"$out/Utyug" "$data/runtime" --utug "$out/UtugData/runtime/utug.rig"
if [[ ${RENDER:-0} != 1 ]]; then exit 0; fi

for test in Hero Portrait; do
    "${CXX:-c++}" -std=c++20 -O2 "Tests/$test.cpp" -o "$out/$test"
done
for name in Tsarev Utyug; do
    folder="$out/$name"
    mkdir -p "$folder/runtime"
    cp "$data/runtime/hero.gait" "$folder/runtime/"
    if [[ $name == Tsarev ]]; then
        cp -R "$data/hero" "$folder/"
        "$out/Portrait" "$data/runtime/hero.rig" "$folder/runtime/hero.rig"
    else
        cp -R "$out/UtugData/utug" "$folder/hero"
        cp "$out/UtugData/runtime/utug.rig" "$folder/runtime/hero.rig"
    fi
    "$out/Hero" "$folder/runtime" --pose "$folder/idle.bin" idle .23
    blender -b --factory-startup -t 2 --python-exit-code 1 -P Tests/PortraitPreview.py -- \
        "$folder" "$folder" "$folder" --two-keys --views front angle side --samples 20
done
python3 Tests/PortraitBoard.py "$out/Tsarev" "$out/Utyug" "$out/Pairs" duo
