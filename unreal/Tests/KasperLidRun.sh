#!/usr/bin/env bash
# From unreal/. RENDER=1 adds the matched Cycles exposures.
set -euo pipefail
export OPENBLAS_NUM_THREADS=1 PYTHONDONTWRITEBYTECODE=1
mkdir -p "${KASPER_TMP:-Saved}" Saved
d=$(mktemp -d "${KASPER_TMP:-Saved}/KasperLidTest.XXXXXXXX")
echo "Output $d"
base=2d291b3fde7fdf1d11a2fc6e6e6bf9d44a265e84
mkdir "$d"/{Red,Grey,Report,src,end}
git archive "$base" Content/Python/Kasper | tar -xf - -C "$d/src"
# Preserve the normal-only comparison before the later lash and eye finish.
git archive ebee794ba66a6ef67f7653eba411126e244f4a43 Content/Python/Kasper | tar -xf - -C "$d/end"
for name in Before After; do
    src=$d/end/Content/Python/Kasper
    if [[ $name == Before ]]; then src=$d/src/Content/Python/Kasper; fi
    python3 "$src/KasperBake.py" --seated --out "$d/$name"
    ln -s "../$name" "$d/Red/$name"
    python3 Tests/KasperOutfit.py "$d/$name" "$d/Grey/$name"
done
flags=(-std=c++20 -O2 -Wall -Wextra -Wshadow -Werror -pedantic)
"${CXX:-g++}" "${flags[@]}" Tests/KasperLidSweep.cpp -o "$d/Sweep"
for look in Red Grey; do
    "$d/Sweep" "$d/$look"/{Before,After}/runtime/kasper.rig "$d/Report/$look.csv" "$d/Report/$look-trace.csv"
done
python3 Tests/KasperLidScan.py "$d"
python3 Tests/KasperLidChart.py "$d/Report/Red-trace.csv" "$d/Report/Trace.png"
if [[ ${RENDER:-0} == 1 ]]; then
    "${CXX:-g++}" "${flags[@]}" Tests/Kasper.cpp -o "$d/Kasper"
    python3 Tests/KasperLidRender.py "$d"
fi
