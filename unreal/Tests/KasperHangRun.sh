#!/usr/bin/env bash
# From unreal/. Set RENDER=1 to export ten wardrobe and fourteen arm comparisons.
set -euo pipefail
export OPENBLAS_NUM_THREADS=1 PYTHONDONTWRITEBYTECODE=1
mkdir -p "${KASPER_TMP:-Saved}"
d=$(mktemp -d "${KASPER_TMP:-Saved}/KasperHang.XXXXXXXX")
echo "Output $d"
mkdir -p "$d"/{src,end,Final/Arms}
# Freeze both sides before the raised hem changed the Ramen atlas and Body topology.
git archive 85e06e03a317003ebb77673a03c1da0a466b56bf Content/Python/Kasper | tar -xf - -C "$d/end"
git archive 3947293d1093eb26646a4606f7315fc1eaa74eab Content/Python/Kasper | tar -xf - -C "$d/src"
for name in Kasper KasperSeat; do
    "${CXX:-g++}" -std=c++20 -O2 -Wall -Wextra -Wshadow -pedantic -Werror "Tests/$name.cpp" -o "$d/$name"
done
python3 "$d/src/Content/Python/Kasper/KasperBake.py" --seated --ramen --out "$d/Data"
python3 "$d/end/Content/Python/Kasper/KasperBake.py" --seated --ramen --out "$d/Final/Data"
python3 Tests/KasperOutfit.py "$d/Data" "$d/Before"
python3 Tests/KasperOutfit.py "$d/Data" "$d/After" --outfit ramen
python3 Tests/KasperOutfit.py "$d/Final/Data" "$d/Final/After" --outfit ramen
for name in kasper kasper_melange; do
    "$d/Kasper" "$d/Final/Data/runtime/$name.rig" "$d/Poses"
done
"$d/KasperSeat" "$d/Final/Data/runtime/kasper_melange.rig" "$d/Final/Data/runtime/kasper_seated.pose"
ln -s ../After "$d/Final/Before"
for name in Before After; do ln -s "../$name" "$d/Final/Arms/$name"; done
for p in "$d/Before" "$d/After" "$d/Final/After"; do
    "$d/Kasper" "$p/runtime/kasper.rig" "$p"
done
python3 Tests/KasperHangScan.py "$d/Final"
if [[ ${RENDER:-0} == 1 ]]; then
    render() {
        local p=$1
        shift
        blender -b --factory-startup -t 3 --python-exit-code 1 -P Tests/KasperRamenPreview.py -- \
            "$p" "$p" "${p}Frames" "$@"
    }
    for p in "$d/Before" "$d/After" "$d/Final/After"; do render "$p"; done
    ln -s ../AfterFrames "$d/Final/BeforeFrames"
    for name in Before After; do render "$d/Final/Arms/$name" --arms; done
    python3 Tests/KasperBoard.py "$d/Before" "$d/After" "$d/Report" --fit ramen
    python3 Tests/KasperHangScan.py "$d/Final" --pairs
fi
