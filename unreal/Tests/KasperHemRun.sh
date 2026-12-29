#!/usr/bin/env bash
# From unreal/. RENDER=1 adds fifteen pairs from identical Cycles cameras.
set -euo pipefail
export OPENBLAS_NUM_THREADS=1 PYTHONDONTWRITEBYTECODE=1
mkdir -p "${KASPER_TMP:-Saved}"
d=$(mktemp -d "${KASPER_TMP:-Saved}/KasperHem.XXXXXXXX")
echo "Output $d"
mkdir -p "$d"/{src,end,Close}
# Keep the raised-hem comparison independent of later changes to the hands.
git archive 9532ff498f3ffacdc9b3fd8683d541a3f4252795 Content/Python/Kasper | tar -xf - -C "$d/end"
git archive 85e06e03a317003ebb77673a03c1da0a466b56bf Content/Python/Kasper | tar -xf - -C "$d/src"
for name in Kasper KasperSeat; do
    "${CXX:-g++}" -std=c++20 -O2 -Wall -Wextra -Wshadow -pedantic -Werror "Tests/$name.cpp" -o "$d/$name"
done
python3 "$d/src/Content/Python/Kasper/KasperBake.py" --seated --ramen --out "$d/Previous"
python3 "$d/end/Content/Python/Kasper/KasperBake.py" --seated --ramen --out "$d/Data"
python3 Tests/KasperOutfit.py "$d/Previous" "$d/Before" --outfit ramen
python3 Tests/KasperOutfit.py "$d/Data" "$d/After" --outfit ramen
for name in kasper kasper_melange; do
    "$d/Kasper" "$d/Data/runtime/$name.rig" "$d/Poses"
done
"$d/KasperSeat" "$d/Data/runtime/kasper_melange.rig" "$d/Data/runtime/kasper_seated.pose"
for name in Before After; do
    "$d/Kasper" "$d/$name/runtime/kasper.rig" "$d/$name"
    ln -s "../$name" "$d/Close/$name"
done
python3 Tests/KasperHemScan.py "$d"
if [[ ${RENDER:-0} == 1 ]]; then
    render() {
        local p=$1
        shift
        blender -b --factory-startup -t 4 --python-exit-code 1 -P Tests/KasperRamenPreview.py -- \
            "$p" "$p" "${p}Frames" "$@"
    }
    for name in Before After; do
        render "$d/$name"
        render "$d/Close/$name" --hem
    done
    python3 Tests/KasperHemScan.py "$d" --pairs
    # Additional view from the original arm pose through both changes.
    mkdir -p "$d/old"
    git archive 3947293d1093eb26646a4606f7315fc1eaa74eab Content/Python/Kasper | tar -xf - -C "$d/old"
    python3 "$d/old/Content/Python/Kasper/KasperBake.py" --ramen --out "$d/First"
    python3 Tests/KasperOutfit.py "$d/First" "$d/Standing" --outfit ramen
    "$d/Kasper" "$d/Standing/runtime/kasper.rig" "$d/Standing"
    render "$d/Standing" --views torso
    python3 Tests/KasperBoard.py "$d/Standing" "$d/After" "$d/Report/Standing" --fit standing
fi
