#!/usr/bin/env bash
# From unreal/ with bpy 4.3, ImageMagick, DejaVu Sans and prepared actors.
set -euo pipefail
out=${1:?bash Tests/PhoneMacro.sh OUT [DATA UTUG]}
data=${2:-Content/PosadkaData}
utug=${3:-$data}
export PYTHONDONTWRITEBYTECODE=1
export PYTHONPATH="../tools/unreal:Content/Python:Tests:${PYTHONPATH:-}"
mkdir -p "$out"
build() {
    "${CXX:-c++}" -std=c++20 -O2 -pipe -Wall -Wextra -Wshadow -pedantic -Werror -UNDEBUG \
        -ISource/Posadka35 "Tests/$1.cpp" -o "$out/$1"
}
build Handset
"$out/Handset" "$out/phone.p35"
build PhoneContact
"$out/PhoneContact" "$data" "$utug" >"$out/After.csv"
build PhoneMacro
"${P35_BPY:-python3}" Tests/PhoneMacro.py "$data" "$utug" "$out" --samples 20
for actor in hero utug; do
    name=Царёв
    if [[ $actor == utug ]]; then name=Утюг; fi
    read -r middle0 ring0 middle1 ring1 < <(awk -F, -v actor="$actor" '
        $1==120 && $2==actor && $3=="right" {start[$4]=$6; pressed[$4]=$7}
        END {printf "%.2f %.2f %.2f %.2f\n",start["middle"], start["ring"], pressed["middle"], pressed["ring"]}
    ' "$out/After.csv" | tr . ,)
    convert "$out/$actor-before.png" "$out/$actor-after.png" +append +repage \
        -background '#101c28' -gravity north -splice 0x55 -gravity south -splice 0x45 \
        -fill '#101c28' -draw 'rectangle 470,55 473,396' -font DejaVu-Sans-Bold -pointsize 23 \
        -gravity north -fill '#ffcf95' -annotate +0+13 "$name    /    0,85 с" \
        -gravity northwest -fill white -annotate +18+13 'До' -gravity northeast -annotate +18+13 'После' \
        -gravity southwest -font DejaVu-Sans -pointsize 19 -fill '#d3e4ec' \
        -annotate +16+11 "Средний  $middle0 мм      Безымянный  $ring0 мм" \
        -annotate +488+11 "Средний  $middle1 мм      Безымянный  $ring1 мм" "$out/$actor.png"
done
convert "$out/hero.png" "$out/utug.png" -append +repage -gravity south -background '#202e3d' -splice 0x46 \
    -font DejaVu-Sans -pointsize 18 -fill '#d3e4ec' -annotate +0+12 \
    'Зазор до крышки    /    P35H и Handset    /    Blender 4.3 Cycles вне UE' \
    -sampling-factor 4:2:0 -quality 82 "$out/Pressure.jpg"
