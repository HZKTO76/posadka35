#!/usr/bin/env bash
# Из unreal/ с P35M после TyreFlex. Для Blender задать RENDER=1 и
# передать вторым аргументом диски после BrakeCarrier (check_brake_fit.sh).
set -euo pipefail
cd "$(dirname "$0")/.."
input=${1:?Укажите каталог P35M шин после TyreFlex}
base=41d2a1e6ba4c442d28f9170f24525de28263585f
mkdir -p Saved
d=$(mktemp -d "${P35_TEST_ROOT:-$PWD/Saved}/Rebound.XXXXXX")
echo "$d"
mkdir "$d"/{Archive,Base,New}
export PYTHONDONTWRITEBYTECODE=1 OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1
git -C .. archive "$base" unreal/Source unreal/Tests unreal/Content/Python/make_materials.py |
    tar -xf - -C "$d/Archive"
cp "$d/Archive/unreal/Content/Python/make_materials.py" "$d/Base/material.py"
capture() {
    PYTHONPATH="$PWD/Tests${PYTHONPATH:+:$PYTHONPATH}" python3 - "$1" <<'PY'
from pathlib import Path
import sys
import BankCapture as bank

bank.guard(Path(sys.argv[1]), bank.source(Path('Source/Posadka35/PosadkaCar.cpp')))
PY
}
(cd "$d/Archive/unreal" && capture "$d/Base")
capture "$d/New"
cut -d, -f1-36 "$d/New/guard.csv" | cmp - "$d/Base/guard.csv"
python3 Tests/ReboundPhases.py "$d/New/guard.csv" > "$d/New/Phases.csv"
python3 Tests/ReboundGuard.py > "$d/New/GuardCases.csv"
python3 Tests/TyreShader.py "${DXC:-dxc}" | tee "$d/New/SM6.log"
"${CXX:-g++}" -std=c++20 -O3 -Wall -Wextra -Wshadow -Werror -pedantic Tests/CordCut.cpp -o "$d/Cord"
for name in stock_{samara,niva_trail}_tyre_{l,r}; do
    "$d/Cord" "$input" "$d/cut" 0 1 "$name" --heel > "$d/$name.csv"
done
python3 Tests/BankSurface.py "$d/New" "$d" "$d" --before-material "$d/Base/material.py" \
    --landings-only --dxc "${DXC:-dxc}"
# Сравниваем последовательно. В первом переходе неизменна вся нагруженная
# сетка, во втором сохраняются свободная шина и протектор под нагрузкой.
rebound=899857cc9e2bb7a8e5a221b92ab0d9876beb2385
git show "$rebound:unreal/Content/Python/make_materials.py" > "$d/rebound.py"
python3 Tests/ReboundMesh.py "$d/cut" "$d/New/guard.csv" "$d/New" \
    --after-material "$d/rebound.py" --before "$d/Base/guard.csv" --before-material "$d/Base/material.py"
for test in SidewallContact SidewallRoll SidewallCross; do
    python3 "Tests/$test.py" "$d/cut" "$d/New/guard.csv" "$d/rebound.py" "$d/New/$test.csv"
done
if [[ ${RENDER:-0} == 1 ]]; then
    python3 Tests/SidewallView.py "$d/cut" "$d/New/guard.csv" "$d/rebound.py" "$d/Render"
    python3 Tests/ReboundView.py "$d/cut" "${2:?Нужны готовые P35M дисков}" "$d/Base" "$d/New" "$d/Render"
fi
echo "Tyre rebound OK   $d"
