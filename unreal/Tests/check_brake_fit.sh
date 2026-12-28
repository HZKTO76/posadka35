#!/usr/bin/env bash
# Из unreal/ после RestoreData. Нужны Bash, GCC 14 с C++20 и Node.
# Сравнение с 0458fb9 требует этот коммит в локальном Git.
set -euo pipefail
cd "$(dirname "$0")/.."
d=Content/PosadkaData
mkdir -p Saved
q=$(mktemp -d Saved/BrakeReview.XXXXXX)
echo "$q"
mkdir -p "$q"/{raw,barrels,old}
compile() {
    "${CXX:-g++}" -std=c++20 -Wall -Wextra -Werror -pedantic "$2" "Tests/$1.cpp" -o "$q/$1"
}

for t in WheelTrim MatizRim NivaRim NivaTyre RimBarrel RimFittings FactoryBrake BrakeParts \
         BrakeCarrier BrakeAssembly BrakeClearance BrakeSweep BareSeat HalfshaftClearance LinkTravel LinkRims EngineMount; do
    compile "$t" -O3
done
for t in BrakeShield RearClearance WheelLiner BrakeLines ShaftFloor; do compile "$t" -Og; done

# Как в PosadkaBake, сначала маркируем вентиль и крепёж.
"$q/MatizRim" "$d" "$q/raw"
(cd .. && "unreal/$q/NivaRim" "unreal/$q/raw")
"$q/WheelTrim" "$d" "$q/raw"
"$q/NivaTyre" "$q/raw" "$q/raw"
"$q/RimBarrel" "$d/meshes" "$q/barrels" > "$q/Barrels.csv"
cp "$q/barrels/"*.p35 "$d/meshes/"mod_tyre_*.p35 "$q/raw/"
"$q/RimFittings" "$q/raw" "$q/marked" > "$q/Fittings.csv"
"$q/BrakeCarrier" "$q/marked" "$q/wheels"
"$q/BareSeat" "$q/wheels" > "$q/Bare.csv"
"$q/FactoryBrake" "$d" "$q/stock"
"$q/BrakeParts" "$d/meshes" "$q/tuned"
"$q/BrakeAssembly" "$q/stock" "$q/near" "$q/far" > "$q/Assembly.csv"
"$q/BrakeShield" "$d" > "$q/Shield.csv"
"$q/RearClearance" "$d" > "$q/Rear.csv"
"$q/WheelLiner" "$d" > "$q/WheelLiner.csv"
"$q/BrakeLines" "$q/stock" "$q/tuned" > "$q/Lines.csv"
"$q/HalfshaftClearance" "$q/near" "$q/far" > "$q/Halfshaft.csv"
"$q/ShaftFloor" > "$q/ShaftFloor.csv"
"$q/EngineMount" "$q/wheels" "$q/near" > "$q/EngineMount.csv"
"$q/LinkTravel" > "$q/Travel.csv" 2> "$q/Cost.log"
"$q/LinkRims" "$q/wheels" > "$q/LinkRims.csv"
node ../tools/test/unreal-style.mjs "$q/BrakeClearance" "$d" --pairs "$d/meshes" > "$q/pairs.txt"
awk '{print $1,$2,$3}' "$q/pairs.txt" > "$q/sweep.txt"
for level in near far; do
    "$q/BrakeClearance" "$q/wheels" "$q/$level" "$q/tuned" "$q/pairs.txt" > "$q/$level.csv"
    "$q/BrakeSweep" "$q/wheels" "$q/$level" "$q/tuned" "$q/sweep.txt" > "$q/$level-static.csv"
    "$q/BrakeSweep" "$q/wheels" "$q/$level" "$q/tuned" "$q/sweep.txt" --dent-limit > "$q/$level-dent.csv"
    "$q/BrakeSweep" "$q/marked" "$q/$level" "$q/tuned" "$q/sweep.txt" > "$q/$level-open.csv"
done
cmp "$q/near.csv" "$q/far.csv"

if [[ ${1:-} == --baseline ]]; then
    git archive 0458fb9780cdbf73c29bf2c6233e1f519316cfe3 Source Tests/FactoryBrake.cpp | tar -x -C "$q/old"
    "${CXX:-g++}" -std=c++20 -O3 "$q/old/Tests/FactoryBrake.cpp" -o "$q/old/FactoryBrake"
    "$q/old/FactoryBrake" "$d" "$q/old/stock"
    ret=0
    "$q/BrakeClearance" "$q/marked" "$q/old/stock" "$q/tuned" "$q/pairs.txt" > "$q/before.csv" || ret=$?
    test "$ret" -eq 1
    awk -F, 'NR>1 && ($5+$6)>0 {bad++} END {exit !(bad==288 && NR==8857)}' "$q/before.csv"
fi
echo "BrakeFit OK   $q"
