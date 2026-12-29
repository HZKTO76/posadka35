#!/usr/bin/env bash
# From unreal/ after Tests/Carry.sh or Tests/CarryWalk.sh. Read old files
# without switching branches. Set BPY to a Python with bpy 4.3 if needed.
set -euo pipefail
if [[ $# != 2 ]]; then
    echo 'usage: bash Tests/UtugCompare.sh <Carry.sh folder> <output>' >&2
    exit 2
fi
export PYTHONDONTWRITEBYTECODE=1 OPENBLAS_NUM_THREADS=1
base=4d1b7a80a19cc12e88479553552455109752aeee
current=$1
out=$2
old="$out/Source/Utug"
mkdir -p "$old" "$out/BeforeData"
for module in UtugBake UtugLids; do
    git show "$base:unreal/Content/Python/Utug/$module.py" > "$old/$module.py"
done
before="$out/BeforeData"
PYTHONPATH="$PWD/Content/Python/Kasper" python3 "$old/UtugBake.py" --src ../ppl --out "$before" > "$out/before.json"
cp -R "$current/Data/kasper" "$before/"
cp "$current/Data/runtime/"{hero.gait,kasper.rig,kasper_carry.pose,kasper_seated.pose} "$before/runtime/"
"$current/read" "$before/runtime" "$out/BeforePoses"
if [[ ${POSES_ONLY:-0} == 1 ]]; then exit 0; fi

bash Tests/UtugPortraitView.sh "$before" "$current/Data" "$out"
lift() {
    local args=(-- "$1" "$2" "$3" --states after --views faces cinema --samples "${LIFT_SAMPLES:-22}")
    if [[ -n ${BPY:-} ]]; then
        "$BPY" Tests/CarryView.py "${args[@]}"
    else
        blender -b --factory-startup --python-exit-code 1 -P Tests/CarryView.py "${args[@]}"
    fi
}
lift "$before" "$out/BeforePoses" "$out/LiftBefore"
lift "$current/Data" "$current/Poses" "$out/LiftAfter"
python3 Tests/UtugSceneBoard.py "$out/LiftBefore" "$out/LiftAfter" "$out/Pairs"
