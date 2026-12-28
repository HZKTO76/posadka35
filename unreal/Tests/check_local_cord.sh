#!/usr/bin/env bash
# Из unreal/ — bash Tests/check_local_cord.sh [--baseline]
# Для сравнения нужен Git с базой 4f38aa2. Все стенды автономны.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p Saved
q=$(mktemp -d Saved/LocalStrike.XXXXXX)
echo "$q"
build() {
    "${CXX:-g++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic -O3 "$1" -o "$2"
}
for f in LocalStrike LocalLoad CordSweep TyreFailure TyreLoad;do
    build "Tests/$f.cpp" "$q/$f"
    "$q/$f" > "$q/$f.csv"
done
"$q/LocalStrike" --profile > "$q/Threshold.csv"

if [[ ${1:-} == --baseline ]]; then
    mkdir -p "$q/old/Tests"
    git archive 4f38aa281ff0d88b798ca6626ae208626a0c859a Source/Posadka35 | tar -x -C "$q/old"
    cp Tests/{LocalStrike.cpp,LocalStrikeRig.h,BeadRig.h} "$q/old/Tests/"
    build "$q/old/Tests/LocalStrike.cpp" "$q/old/LocalStrike"
    for mode in LocalStrike Threshold;do
        args=()
        if [[ $mode == Threshold ]];then args=(--profile);fi
        ret=0
        "$q/old/LocalStrike" "${args[@]}" > "$q/old/$mode.csv" || ret=$?
        test "$ret" -eq 1
    done
    awk -F, 'NR>1 && $17==0 {bad++} END {exit !(NR==20161 && bad==1728)}' "$q/old/LocalStrike.csv"
    # Порог одиночного удара не должен меняться у любой из 96 шин.
    for dir in "$q" "$q/old"; do
        awk -F, '$3=="fresh" {print}' "$dir/LocalStrike.csv" > "$dir/fresh.csv"
    done
    # Карта ушибов хранится во float. Отдельно ограничиваем погрешность
    # усталости. Порог, состояние маски и параметры разрыва должны совпасть.
    paste -d, "$q/fresh.csv" "$q/old/fresh.csv" | awk -F, '
        NF!=34 {bad++}
        {for(i=1;i<=17;i++) if(i!=13 && $i!=$(i+17)) bad++}
        ($13-$30>2e-8 || $30-$13>2e-8) {bad++}
        END {exit !(NR==1152 && !bad)}'
fi
echo "LocalCord OK   $q"
