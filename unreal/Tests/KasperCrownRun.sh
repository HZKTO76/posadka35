#!/usr/bin/env bash
# From unreal/. RENDER=1 adds twelve pairs on the same C++ gaze target.
set -euo pipefail
export OPENBLAS_NUM_THREADS=1 PYTHONDONTWRITEBYTECODE=1
mkdir -p "${KASPER_TMP:-Saved}"
d=$(mktemp -d "${KASPER_TMP:-Saved}/KasperCrown.XXXXXXXX")
echo "Output $d"
base=a0ad9ab20f88bed90a29c9ee83bf6e2098e488cf
mkdir "$d"/{Report,src,end}
# Preserve the forelock comparison before the later standing arm adjustment.
git archive f82bb18ce35711d13793b002eb947900cd87ee2a Content/Python/Kasper | tar -xf - -C "$d/end"
git archive "$base" Content/Python/Kasper | tar -xf - -C "$d/src"
flags=(-std=c++20 -O2 -Wall -Wextra -Wshadow -Werror -pedantic)
for test in Kasper KasperSeat KasperGaze KasperFocus; do
    "${CXX:-g++}" "${flags[@]}" "Tests/$test.cpp" -o "$d/$test"
done
for name in Before After; do
    src=$d/end/Content/Python/Kasper
    if [[ $name == Before ]]; then src=$d/src/Content/Python/Kasper; fi
    python3 "$src/KasperBake.py" --seated --out "$d/$name"
    p="$d/$name"
    rig="$p/runtime/kasper.rig"
    "$d/Kasper" "$rig" "$d/Stand" "$p.bin"
    "$d/KasperGaze" "$rig" "$p.gaze"
    "$d/KasperFocus" "$rig" "$p-focus.gaze" "$p/neutral.bin"
done
cmp "$d"/{Before,After}/runtime/kasper_seated.pose
"$d/KasperSeat" "$d/After/runtime/kasper_melange.rig" "$d/After/runtime/kasper_seated.pose"
cp "$d/After-focus.gaze" "$d/Focus.gaze"
python3 Tests/KasperContactScan.py "$d" "$d/Report/Blink.csv"
python3 Tests/KasperBlinkNormals.py "$d" "$d/Report/Normals.csv"
python3 Tests/KasperGaze.py "$d" "$d/Report/Gaze.csv"
python3 Tests/KasperFocusScan.py "$d" "$d/Report/Focus.csv"
python3 Tests/KasperCrownContact.py "$d"
python3 Tests/KasperCrownScan.py "$d"
if [[ ${RENDER:-0} == 1 ]]; then
    for name in Before After; do
        p="$d/$name"
        blender -b --factory-startup -t 3 --python-exit-code 1 -P Tests/KasperCrownPreview.py -- \
          "$p" "$p" "${p}Frames"
    done
    python3 Tests/KasperCrownScan.py "$d" --pairs
fi
