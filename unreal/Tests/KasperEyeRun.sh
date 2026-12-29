#!/usr/bin/env bash
# From unreal/. RENDER=1 adds 17 historical eye pairs or 15 historical --portrait pairs.
set -euo pipefail
export OPENBLAS_NUM_THREADS=1 PYTHONDONTWRITEBYTECODE=1
mkdir -p Saved
eyes=2f868431ecb5b7f24e7b7729483855f283d9ca57
case ${1:-} in
    --portrait) fit=portrait; suite=KasperPortrait; samples=28; base=$eyes ;;
    '') fit=eyes; suite=KasperEye; samples=32; base=94506067eb8077922181e669b9a34c240523a283 ;;
    *) echo "Usage: $0 [--portrait]" >&2; exit 2 ;;
esac
d=$(mktemp -d "${KASPER_TMP:-Saved}/${suite}Test.XXXXXXXX")
echo "Output $d"
mkdir -p "$d/Red/Pairs" "$d/Grey/Pairs" "$d/src" "$d/stand"
git archive "$base" Content/Python/Kasper | tar -xf - -C "$d/src"
# Preserve the historical before/after topology. KasperEyesDetailRun.sh tests the live red shirt.
variant=90001d10856fb052d5b0758901c32b8e0508b1b9
if [[ $fit == eyes ]]; then variant=$eyes; fi
mkdir "$d/variant"
git archive "$variant" Content/Python/Kasper | tar -xf - -C "$d/variant"
live=$d/variant/Content/Python/Kasper
flags=(-std=c++20 -O2 -Wall -Wextra -Wshadow -Werror -pedantic)
for name in Kasper KasperSeat KasperGaze KasperFocus; do
    "${CXX:-g++}" "${flags[@]}" Tests/$name.cpp -o "$d/$name"
done
for name in Before After; do
    code=$live
    if [[ $name == Before ]]; then code=$d/src/Content/Python/Kasper; fi
    red=$d/Red/$name
    grey=$d/Grey/$name
    python3 "$code/KasperBake.py" --seated --out "$red"
    python3 Tests/KasperOutfit.py "$red" "$grey"
    cp "$red/runtime/kasper_seated.pose" "$grey/runtime/"
    "$d/KasperSeat" "$grey/runtime/kasper.rig" "$grey/runtime/kasper_seated.pose"
    for look in Red Grey; do
        m=$d/$look/$name
        # The facial sweep shares its rig with the seated actor. Keep
        # the standing test files out of the portrait output directory.
        "$d/Kasper" "$m/runtime/kasper.rig" "$d/stand" "$m.bin"
        "$d/KasperGaze" "$m/runtime/kasper.rig" "$m.gaze"
        if [[ $look == Grey ]]; then
            "$d/Kasper" "$m/runtime/kasper.rig" "$m" --seated "$m/runtime/kasper_seated.pose"
        elif [[ $fit == portrait ]]; then
            # Both red models look towards the same fixed camera target.
            "$d/KasperFocus" "$m/runtime/kasper.rig" "$m.aim" "$m/neutral.bin"
            cp "$d/stand/closed.bin" "$m/"
        else
            cp "$d/stand/neutral.bin" "$d/stand/closed.bin" "$m/"
        fi
        if [[ ${RENDER:-0} == 1 ]]; then
            blender -b --factory-startup -t 4 --python-exit-code 1 -P "Tests/${suite}Preview.py" -- \
                "$m" "$m" "${m}Frames" --look "${look,,}" --samples "$samples"
        fi
    done
done
for look in Red Grey; do
    p=$d/$look
    mkdir "$p/Focus"
    "$d/KasperFocus" "$p/After/runtime/kasper.rig" "$p/Focus.gaze" "$p/Focus/neutral.bin"
    python3 Tests/KasperGaze.py "$p" "$p/Pairs/Gaze.csv"
    python3 Tests/KasperContactScan.py "$p" "$p/Pairs/Blink.csv"
    python3 Tests/KasperFocusScan.py "$p" "$p/Pairs/Focus.csv"
    if [[ $fit == portrait ]]; then
        python3 Tests/KasperBlinkNormals.py "$p" "$p/Pairs/Normals.csv"
    fi
    if [[ ${RENDER:-0} == 1 ]]; then
        python3 Tests/KasperBoard.py "$p/Before" "$p/After" "$p/Pairs" --fit "$fit-${look,,}"
    fi
    python3 "Tests/${suite}Scan.py" "$p" "$p/Pairs"
done
# Only the red portrait is posed for the fourth reference. Keep exactly
# the same model for both captures of the optional focus adjustment.
if [[ $fit == eyes && ${RENDER:-0} == 1 ]]; then
    p=$d/Red
    for item in runtime kasper kasper.json; do ln -s "../After/$item" "$p/Focus/$item"; done
    blender -b --factory-startup -t 4 --python-exit-code 1 -P "Tests/${suite}Preview.py" -- \
        "$p/Focus" "$p/Focus" "$p/FocusFrames" --look red --views aligned open --samples "$samples"
    python3 Tests/KasperBoard.py "$p/After" "$p/Focus" "$p/Pairs/Target" --fit focus
fi
python3 Tests/KasperOutfit.py "$d/Red/After" "$d/Grey/Standing"
"$d/Kasper" "$d/Grey/Standing/runtime/kasper.rig" "$d/Grey/Standing"
python3 Tests/KasperSeatScan.py "$d/Grey/Standing" "$d/Grey/After" "$d/Grey/Pairs/Seat.json" --check
