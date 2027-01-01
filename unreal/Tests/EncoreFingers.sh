#!/usr/bin/env bash
# Из unreal/ с подготовленными P35H, P35G и костюмами P35W. Нужны C++20,
# Python с bpy 4.3, ImageMagick и DejaVu Sans.
set -euo pipefail
out=${1:?bash Tests/EncoreFingers.sh results [PosadkaData [UtugData [WardrobeData [BeforeWear]]]]}
data=${2:-Content/PosadkaData}
utug=${3:-$data}
wear=${4:-$data}
before=${5:-$wear}
export PYTHONPATH="../tools/unreal:Content/Python:Tests:${PYTHONPATH:-}"
export PYTHONDONTWRITEBYTECODE=1
mkdir -p "$out"
# Одинаковые заголовки и риги для сравнения. Из #305 нужен только экспортёр.
git show 8197206f564ea5aec424df8b940a5d4253b066e0:unreal/Tests/FirstFrame.cpp > "$out/FirstBefore.cpp"
"${CXX:-c++}" -std=c++20 -O1 -pipe -ITests "$out/FirstBefore.cpp" -o "$out/FirstBefore"
"${CXX:-c++}" -std=c++20 -O1 -pipe Tests/FirstFrame.cpp -o "$out/FirstAfter"
for side in before after; do
    clothes=$wear
    if [[ $side == before ]]; then clothes=$before; fi
    "${P35_BPY:-python3}" Tests/EncoreFingers.py "$out/First${side^}" "$data" "$utug" "$clothes" "$out" "$side"
done
convert \
    \( "$out/before-4.53.png" "$out/after-4.53.png" +append +repage -background '#101c28' -gravity north -splice 0x52 \
       -font DejaVu-Sans-Bold -pointsize 23 -fill '#ffd298' -annotate +0+12 'Утюг    /    4,53 с' \
       -gravity northwest -fill '#edf5fa' -annotate +21+12 'До' -gravity northeast -annotate +21+12 'После' \) \
    \( "$out/before-5.75.png" "$out/after-5.75.png" +append +repage -background '#101c28' -gravity north -splice 0x52 \
       -font DejaVu-Sans-Bold -pointsize 23 -fill '#ffd298' -annotate +0+12 'Утюг    /    5,75 с' \) \
    \( "$out/before-7.60.png" "$out/after-7.60.png" +append +repage -background '#101c28' -gravity north -splice 0x52 \
       -font DejaVu-Sans-Bold -pointsize 23 -fill '#ffd298' -annotate +0+12 'Царёв    /    7,60 с' \) \
    -append +repage -background '#101c28' -gravity south -splice 0x54 -fill '#101c28' \
    -draw 'rectangle 624,52 627,489 rectangle 624,542 627,979 rectangle 624,1032 627,1469' -font DejaVu-Sans -pointsize 20 -fill '#c6d5e0' \
    -annotate +0+15 '«На спор»    /    FirstFrame   ·   P35H и P35G    /    Blender 4.3 Cycles вне UE' \
    -sampling-factor 4:2:0 -quality 81 "$out/EncoreFingers.jpg"
