#!/usr/bin/env bash
# From unreal/ after FirstReview.sh. Compare the two versions on the same
# witness camera, then show two in-cut frames from the current take.
set -euo pipefail
data=${1:?Usage: KeyBoard.sh PosadkaData UtugData WardrobeData OUT}
utug=$2
wear=$3
out=$4
base=f159df9c039c66e9752886b6620e59738b80ead0
test -x "$out/FirstFrame"
mkdir -p "$out/key-baseline"
git archive "$base" Source/Posadka35 Tests/FirstFrame.cpp | tar -xf - -C "$out/key-baseline"
"${CXX:-c++}" -std=c++20 -O2 "$out/key-baseline/Tests/FirstFrame.cpp" -o "$out/previous"
if [[ ! -s "$out/garage.p35" ]]; then
    "${CXX:-c++}" -std=c++20 -O2 Tests/BayDetails.cpp -o "$out/BayDetails"
    "$out/BayDetails" "$data/meshes/garage.p35" "$out/garage.p35"
fi
view=("${BPY:-python3}" -B Tests/FirstView.py "$data" "$utug" "$out/garage.p35")
for pair in previous FirstFrame; do
    dir="$out/wide-$pair"
    "$out/$pair" "$data" "$utug" "$dir" "$wear" 10.25
    # Evaluation camera only. Keep the original lens in a separate file.
    cp "$dir/shots.csv" "$dir/actual.csv"
    printf 'name,cut,x,y,z,ax,ay,az,fov\n10.25,0,-199,-17,146,-5,-12,132,57\n' > "$dir/shots.csv"
    "${view[@]}" "$dir" "$wear" --width 896 --scope --samples 10
done
"$out/FirstFrame" "$data" "$utug" "$out/hands" "$wear" 10.25 11.1
"${view[@]}" "$out/hands" "$wear" --width 896 --scope --samples 10
bash Tests/FirstBoard.sh "$out/wide-previous" "$out/wide-FirstFrame" "$out" key
