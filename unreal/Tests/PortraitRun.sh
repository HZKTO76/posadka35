#!/usr/bin/env bash
# From unreal/. Optional RENDER=1 needs Blender 4.3 on PATH.
set -euo pipefail
export PYTHONDONTWRITEBYTECODE=1 OPENBLAS_NUM_THREADS=1
d=Saved/PortraitTest
c=Content/PosadkaData
src=$c/runtime/hero.rig
mkdir -p "$d"
compile() {
    "${CXX:-g++}" -O2 -std=c++20 -Wall -Wextra -Wshadow -Werror -pedantic "Tests/$1.cpp" -o "$d/$1" "${@:2}"
}
for tool in Portrait Hero Gait; do compile "$tool"; done
"$d/Gait" "$c/runtime/hero.gait"
for grid in 10 20; do
    suffix=''
    if [[ $grid == 20 ]]; then suffix=fine; fi
    compile Eyelids "-DEYELID_SAMPLES_PER_MM=$grid"
    "$d/Eyelids" "$src" >"$d/base$suffix.csv"
    "$d/Eyelids" "$src" --fit >"$d/fit$suffix.csv"
done
python3 Tests/EyelidPlot.py "$d"
for state in Before Face Hair; do
    root=$d/$state
    mkdir -p "$root"
    if [[ $state == Before ]]; then
        data=$c
    else
        data=$root
        mkdir -p "$data"/{runtime,hero,meshes}
        cp "$c"/hero/*.png "$data/hero"
        cp "$c/runtime/hero.gait" "$data/runtime"
        cp "$c/meshes/saray_steering.p35" "$data/meshes"
        opts=()
        if [[ $state == Face ]]; then opts=(--face); fi
        "$d/Portrait" "$src" "$data/runtime/hero.rig" "${opts[@]}"
    fi
    r=$data/runtime
    "$d/Hero" "$r"
    "$d/Hero" "$r" --motion "$root/motion.bin"
    node ../tools/test/unreal-hero.mjs "$root/motion.bin" "$data"
    cmp "$d/Before/motion.bin" "$root/motion.bin"
    "$d/Hero" "$r" --pose "$root/idle.bin" idle .23
    "$d/Hero" "$r" --pose "$root/car.bin" car .23
    "$d/Hero" "$r" --pose "$root/blink.bin" idle 2.89
    if [[ ${RENDER:-0} == 1 ]]; then
        render=(blender -b --factory-startup -t 4 --python-exit-code 1 -P Tests/PortraitPreview.py -- "$data" "$root")
        if [[ $state != Hair ]]; then "${render[@]}" "$d/Views/$state"; fi
        if [[ $state != Before ]]; then
            "${render[@]}" "$d/Views/${state}Scalp" --views front angle side temple fringe full driver
        fi
    fi
done
python3 Tests/Scalp.py "$d/Face/runtime/hero.rig" "$d/Hair/runtime/hero.rig" --out "$d/Scalp.csv"
python3 Tests/PortraitCheck.py "$src" "$d/Face/runtime/hero.rig" "$d/Face.csv"
if [[ ${RENDER:-0} == 1 ]]; then
    python3 Tests/PortraitBoard.py "$d/Views/FaceScalp" "$d/Views/HairScalp" "$d/ScalpPairs" hair
    python3 Tests/PortraitBoard.py "$d/Views/Before" "$d/Views/Face" "$d/Pairs" face
fi
