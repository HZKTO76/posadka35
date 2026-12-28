#!/usr/bin/env bash
# Из unreal/ с восстановленными данными, C++20, Python 3, NumPy и SciPy.
set -euo pipefail
cd "$(dirname "$0")/.."
export OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1 PYTHONDONTWRITEBYTECODE=1
mkdir -p Saved
q=$(mktemp -d Saved/FootprintCheck.XXXXXX)
echo "$q"
build_tyre_tool() {
    "${CXX:-g++}" -O3 -std=c++20 -Wall -Wextra -Werror -pedantic "$1" -o "$2"
}
for tool in WheelTrim NivaTyre TyreFlex;do build_tyre_tool "Tests/$tool.cpp" "$q/$tool";done
"$q/WheelTrim" Content/PosadkaData "$q/wheels" --stock-only
"$q/NivaTyre" "$q/wheels" "$q/wheels"
"$q/TyreFlex" "$q/wheels" "$q/flex" > "$q/Flex.csv"
python3 Tests/TyreSurface.py "$q/wheels" "$q/flex" > "$q/Surface.csv"
python3 Tests/TyreGroove.py "$q/flex" > "$q/Groove.csv"
compare_footprint() {
    local tests=$1 dest=$2 tyre=stock_samara_tyre_r
    shift 2
    build_tyre_tool "$tests/CordCut.cpp" "$dest/CordCut"
    "$dest/CordCut" "$dest/flex" "$dest/cut" -1.5707963267948966 1 "$tyre" > "$dest/Cut.csv"
    python3 "$tests/TyreFootprint.py" "$dest/flex/$tyre.p35" "$dest/cut/$tyre.p35" "$@" > "$dest/Footprint.csv"
}
compare_footprint Tests "$q" --fine
if [[ ${1:-} == --baseline ]]; then
    # Сравниваем полные цепочки на одной заготовке. Даже у целой
    # шины триангуляция плеча до разрыва зависит от версии TyreFlex.
    base=5932085ec4d718508d2eb96b034ceaece87e1adf
    mkdir "$q/old"
    git archive "$base" Source/Posadka35 Source/PosadkaBake/Private Tests/{CordCut.cpp,TyreSurface.py,TyreFlex.cpp} | tar -x -C "$q/old"
    build_tyre_tool "$q/old/Tests/TyreFlex.cpp" "$q/old/TyreFlex"
    "$q/old/TyreFlex" "$q/wheels" "$q/old/flex" > "$q/old/Flex.csv"
    build_tyre_tool Tests/TrailBand.cpp "$q/TrailBand"
    "$q/TrailBand" "$q/old/flex"
    python3 Tests/TyreShoulder.py "$q/old/flex" "$q/flex" > "$q/Shoulder.csv"
    cp Tests/TyreFootprint.py "$q/old/Tests/"
    compare_footprint "$q/old/Tests" "$q/old" --report
fi
echo "TyreFootprint OK   $q"
