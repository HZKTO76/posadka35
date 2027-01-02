#!/usr/bin/env bash
# Из unreal/ с подготовленными P35G/P35H. Один каталог данных можно передать дважды.
set -euo pipefail
out=${1:?Usage: bash Tests/Locomotion.sh results [PosadkaData [UtugData [--core]]]}
data=${2:-Content/PosadkaData}
utug=${3:-"$data"}
mkdir -p "$out"
read -ra flags <<< "${FLAGS:--O2}"
for file in "$data/runtime/hero.gait" "$data/runtime/hero.rig" "$utug/runtime/utug.rig"; do
    if [[ ! -s "$file" ]]; then echo "Missing $file" >&2; exit 2; fi
done
for test in Gait Hero Footing Locomotion AxisBlend Feet TurnStep PivotPaths StepEdge StepSweep StepCut RunTurns CrouchBlend TrolleyStep LandingStride FeetClip; do
    "${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic "${flags[@]}" -UNDEBUG \
        -I Source/Posadka35 "Tests/$test.cpp" -o "$out/$test"
    args=("$data" "$utug")
    case $test in
        Gait) args=("$data/runtime/hero.gait");;
        Hero) args=("$data/runtime");;
        Footing|Locomotion|AxisBlend) args=();;
        FeetClip) args=("$data" "$out/steps.bin");;
    esac
    case $test in
        Gait|Hero|Footing|FeetClip) "$out/$test" "${args[@]}";;
        *) "$out/$test" "${args[@]}" > "$out/$test.csv";;
    esac
    if [[ $test == PivotPaths ]]; then
        "$out/$test" "$data" "$utug" --extra > "$out/PivotExtra.csv"
        "$out/$test" "$data" "$utug" --reverse > "$out/Reversal.csv"
        python3 -B Tests/Reversal.py "$out"
        python3 -B Tests/StrideCompare.py "$out"
    fi
    if [[ $test == StepSweep ]]; then
        "$out/$test" "$data" "$utug" --diagonal > "$out/StepDiagonal.csv"
    fi
    if [[ $test == RunTurns ]]; then
        "$out/$test" "$data" "$utug" --air > "$out/Air.csv"
    fi
    echo "$test OK"
done
python3 -B Tests/PivotCompare.py Docs/Handoff/Pivot/Before.csv "$out/PivotPaths.csv" --check-plant Docs/Handoff/PivotContact/Before.csv > "$out/PivotCompare.csv"
"$out/PivotPaths" "$data" "$utug" --contact 30 -45 > "$out/PivotLeft.csv"
"$out/PivotPaths" "$data" "$utug" --contact 60 45 > "$out/PivotRight.csv"
if [[ ${4:-} == --core ]]; then exit 0; fi
bash Tests/Follow.sh "$out/follow" "$data" "$utug"
bash Tests/ReunionAdapter/run.sh "$out/reunion"
bash Tests/FaceStage/run.sh "$data/runtime/hero.rig" "$utug/runtime/utug.rig" "$data/runtime/hero.gait" "$out/face"
