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
compare_footprint() {
    local tests=$1 dest=$2 tyre=stock_samara_tyre_r
    shift 2
    build_tyre_tool "$tests/CordCut.cpp" "$dest/CordCut"
    "$dest/CordCut" "$q/flex" "$dest/cut" -1.5707963267948966 1 "$tyre" > "$dest/Cut.csv"
    python3 "$tests/TyreFootprint.py" "$q/flex/$tyre.p35" "$dest/cut/$tyre.p35" "$@" > "$dest/Footprint.csv"
}
compare_footprint Tests "$q"
if [[ ${1:-} == --baseline ]]; then
    # Колесо до разрыва одно на оба прогона. Заново собрать сам разрез
    # и вычислить смещения функцией из соответствующей ревизии.
    base=5932085ec4d718508d2eb96b034ceaece87e1adf
    mkdir "$q/old"
    git archive "$base" Source/Posadka35 Source/PosadkaBake/Private Tests/{CordCut.cpp,TyreSurface.py} | tar -x -C "$q/old"
    cp Tests/TyreFootprint.py "$q/old/Tests/"
    compare_footprint "$q/old/Tests" "$q/old" --report
fi
echo "TyreFootprint OK   $q"
