#!/usr/bin/env bash
# Run from unreal/. RENDER=1 adds sixteen matched Blender comparisons.
set -euo pipefail
export OPENBLAS_NUM_THREADS=1 PYTHONDONTWRITEBYTECODE=1
mkdir -p "${KASPER_TMP:-Saved}"
d=$(mktemp -d "${KASPER_TMP:-Saved}/KasperProfile.XXXXXXXX")
echo "Output $d"
base=50a44a84c8bd1d4ee445e35ce72eab62cf3523f9
mkdir "$d"/{Red,Grey,Report,src,end}
git archive "$base" Content/Python/Kasper | tar -xf - -C "$d/src"
# Preserve the jaw comparison before the later crown and forelock update.
git archive a0ad9ab20f88bed90a29c9ee83bf6e2098e488cf Content/Python/Kasper | tar -xf - -C "$d/end"
flags=(-std=c++20 -O2 -Wall -Wextra -Wshadow -Werror -pedantic)
for test in Kasper KasperSeat KasperGaze KasperFocus; do
    "${CXX:-g++}" "${flags[@]}" "Tests/$test.cpp" -o "$d/$test"
done
for name in Before After; do
    src=$d/end/Content/Python/Kasper
    if [[ $name == Before ]]; then src=$d/src/Content/Python/Kasper; fi
    python3 "$src/KasperBake.py" --seated --out "$d/$name"
    python3 Tests/KasperOutfit.py "$d/$name" "$d/Grey/$name"
    cp "$d/$name/runtime/kasper_seated.pose" "$d/Grey/$name/runtime/"
    ln -s "../$name" "$d/Red/$name"
    for look in Red Grey; do
        p="$d/$look/$name"
        rig="$p/runtime/kasper.rig"
        "$d/Kasper" "$rig" "$d/Stand" "$p.bin"
        "$d/KasperGaze" "$rig" "$p.gaze"
        if [[ $look == Red ]]; then
            "$d/KasperFocus" "$rig" "$d/Red/Focus.gaze" "$p/neutral.bin"
        else
            "$d/Kasper" "$rig" "$p" --seated "$p/runtime/kasper_seated.pose"
        fi
    done
done
cmp "$d"/{Before,After}/runtime/kasper_seated.pose
"$d/KasperSeat" "$d/Grey/After/runtime/kasper.rig" "$d/After/runtime/kasper_seated.pose"
"$d/KasperFocus" "$d/Grey/After/runtime/kasper.rig" "$d/Grey/Focus.gaze"
for look in Red Grey; do
    python3 Tests/KasperContactScan.py "$d/$look" "$d/Report/$look-blink.csv"
    python3 Tests/KasperBlinkNormals.py "$d/$look" "$d/Report/$look-normals.csv"
    python3 Tests/KasperGaze.py "$d/$look" "$d/Report/$look-gaze.csv"
    python3 Tests/KasperFocusScan.py "$d/$look" "$d/Report/$look-focus.csv"
done
python3 Tests/KasperProfileContact.py "$d"
python3 Tests/KasperProfileFold.py "$d"
python3 Tests/KasperProfileScan.py "$d"
if [[ ${RENDER:-0} == 1 ]]; then
    for look in Red Grey; do
        for name in Before After; do
            p="$d/$look/$name"
            blender -b --factory-startup -t 3 --python-exit-code 1 -P Tests/KasperProfilePreview.py -- \
               "$p" "$p" "${p}Frames" --look "${look,,}"
        done
    done
    python3 Tests/KasperProfileScan.py "$d" --pairs
fi
