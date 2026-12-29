#!/usr/bin/env bash
# From unreal/. RENDER=1 adds eleven matched Cycles comparisons.
set -euo pipefail
export OPENBLAS_NUM_THREADS=1 PYTHONDONTWRITEBYTECODE=1
mkdir -p "${KASPER_TMP:-Saved}"
d=$(mktemp -d "${KASPER_TMP:-Saved}/KasperEyesDetail.XXXXXXXX")
echo "Output $d"
base=ebee794ba66a6ef67f7653eba411126e244f4a43
mkdir "$d"/{Red,Grey,Report,src,end}
git archive "$base" Content/Python/Kasper | tar -xf - -C "$d/src"
# Preserve the eye finish comparison before the later cheek and throat changes.
git archive 50a44a84c8bd1d4ee445e35ce72eab62cf3523f9 Content/Python/Kasper | tar -xf - -C "$d/end"
for name in Before After; do
    src=$d/end/Content/Python/Kasper
    if [[ $name == Before ]]; then src=$d/src/Content/Python/Kasper; fi
    python3 "$src/KasperBake.py" --seated --out "$d/$name"
    ln -s "../$name" "$d/Red/$name"
    python3 Tests/KasperOutfit.py "$d/$name" "$d/Grey/$name"
done
flags=(-std=c++20 -O2 -Wall -Wextra -Wshadow -Werror -pedantic)
for test in KasperSeat KasperGaze KasperFocus; do
    "${CXX:-g++}" "${flags[@]}" "Tests/$test.cpp" -o "$d/$test"
done
cmp "$d"/{Before,After}/runtime/kasper_seated.pose
"$d/KasperSeat" "$d/Grey/After/runtime/kasper.rig" "$d/After/runtime/kasper_seated.pose"
for look in Red Grey; do
    for name in Before After; do
        "$d/KasperGaze" "$d/$look/$name/runtime/kasper.rig" "$d/$look/$name.gaze"
    done
    "$d/KasperFocus" "$d/$look/After/runtime/kasper.rig" "$d/$look/Focus.gaze"
    python3 Tests/KasperGaze.py "$d/$look" "$d/Report/$look-gaze.csv"
    python3 Tests/KasperFocusScan.py "$d/$look" "$d/Report/$look-focus.csv"
done
python3 Tests/KasperEyesDetailScan.py "$d"
if [[ ${RENDER:-0} == 1 ]]; then
    "${CXX:-g++}" "${flags[@]}" Tests/Kasper.cpp -o "$d/Kasper"
    python3 Tests/KasperLidRender.py "$d" --eye-detail
fi
