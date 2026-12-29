#!/usr/bin/env bash
# Запуск из unreal/ после TyreFlex. Для воспроизведения старого шейдера
# нужна история до 6404fa5, для Vulkan — DXC, scipy, numpy и vulkan.
set -euo pipefail
cd "$(dirname "$0")/.."
flex=${1:?Укажите каталог 16 штатных боковин P35M после TyreFlex}
mkdir -p Saved
q=$(mktemp -d "$PWD/Saved/SecondStrike.XXXXXX")
echo "$q"
export OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1 PYTHONDONTWRITEBYTECODE=1
for name in Reopen SecondStrike CordCut SecondCut; do
    "${CXX:-g++}" -std=c++20 -O3 -Wall -Wextra -Werror -Wshadow -pedantic "Tests/$name.cpp" -o "$q/$name"
done
"$q/SecondStrike"
"$q/Reopen" > "$q/after.csv"
"$q/SecondCut" "$flex" > "$q/Cost.csv"
# Первое повреждение и геометрия R13 не изменились в этой ветке.
wheel=(1.05 .612120008 stock_samara_tyre_r --heel)
"$q/CordCut" "$flex" "$q/before" "${wheel[@]}" > "$q/before-wheel.csv"
"$q/CordCut" "$flex" "$q/after" "${wheel[@]}" --second -2.0915926535897933 1 > "$q/after-wheel.csv"
python3 Tests/FittingGraph.py -v
python3 Tests/TyreShader.py "${DXC:-dxc}"
git show 6404fa5b2618922985d692ad82d4a7a7fd5a086b:unreal/Content/Python/make_materials.py > "$q/baseline.py"
python3 Tests/SecondContact.py "$q" "$q/baseline.py" > "$q/Contact.json"
echo "SecondStrike OK   $q"
