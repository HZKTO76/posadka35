#!/usr/bin/env bash
# Run from unreal/. Set RENDER=1 to add twenty-one Cycles comparisons.
set -euo pipefail
export OPENBLAS_NUM_THREADS=1 PYTHONDONTWRITEBYTECODE=1
mkdir -p Saved
d=$(mktemp -d Saved/KasperContoursTest.XXXXXXXX)
echo "Output $d"
mkdir -p "$d/Red/Pairs" "$d/Grey/Pairs" "$d/src" "$d/stand"
git archive 54a07cbac131a1c3d6e52e7274afde27d2a5f6a7 Content/Python/Kasper | tar -xf - -C "$d/src"
# Freeze both sides of the jaw-only check, including the original eye poses.
mkdir "$d/variant"
git archive 94506067eb8077922181e669b9a34c240523a283 Content/Python/Kasper | tar -xf - -C "$d/variant"
flags=(-std=c++20 -O2 -Wall -Wextra -Wshadow -Werror -pedantic)
for name in Kasper KasperSeat KasperGaze; do
    "${CXX:-g++}" "${flags[@]}" Tests/$name.cpp -o "$d/$name"
done
for name in Before After; do
    code=$d/variant/Content/Python/Kasper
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
        else
            cp "$d/stand/neutral.bin" "$d/stand/closed.bin" "$m/"
        fi
        if [[ ${RENDER:-0} == 1 ]]; then
            blender -b --factory-startup -t 4 --python-exit-code 1 -P Tests/KasperContoursPreview.py -- \
                "$m" "$m" "${m}Frames" --look "${look,,}" --samples 36
        fi
    done
done
for look in Red Grey; do
    p=$d/$look
    python3 Tests/KasperContoursScan.py "$p/Before" "$p/After" "$p/Pairs/Contours.json"
    python3 Tests/KasperGaze.py "$p" "$p/Pairs/Gaze.csv"
    python3 Tests/KasperContactScan.py "$p" "$p/Pairs/Blink.csv"
    if [[ ${RENDER:-0} == 1 ]]; then
        python3 Tests/KasperBoard.py "$p/Before" "$p/After" "$p/Pairs" --fit "jaw-${look,,}"
    fi
    python3 Tests/KasperContoursAssets.py "$p" "$p/Pairs"
    python3 Tests/KasperContoursChain.py "$p/After" "$p/Pairs/Chain.json"
done
python3 Tests/KasperOutfit.py "$d/Red/After" "$d/Grey/Standing"
"$d/Kasper" "$d/Grey/Standing/runtime/kasper.rig" "$d/Grey/Standing"
python3 Tests/KasperSeatScan.py "$d/Grey/Standing" "$d/Grey/After" "$d/Grey/Pairs/Seat.json" --check
