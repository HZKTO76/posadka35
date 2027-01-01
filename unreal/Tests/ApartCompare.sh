#!/usr/bin/env bash
# Контрольный рендер той же сцены без доворота корпуса после контакта.
# Отличается только временная копия заголовка для автономного экспортёра.
set -euo pipefail
out=${1:?bash Tests/ApartCompare.sh Saved/Apart [PosadkaData] [utug]}
data=${2:-Content/PosadkaData}
utug=${3:-$data}
old="$out/before"
headers="$old/Source/Posadka35"
src=Source/Posadka35
mkdir -p "$old/Tests" "$headers" "$old/scene"
cp Tests/{StarletCast.h,WaveExport.cpp} "$old/Tests/"
cp "$src"/Posadka{StarletStage,SummitStage,SummitScene,ApartStage}.h "$headers/"
sed '/^    PosadkaRest::Settle(Q\.T-Shot,false,Rig,B,/d' "$src/PosadkaApartPose.h" > "$headers/PosadkaApartPose.h"
test "$(wc -l < "$src/PosadkaApartPose.h")" -eq "$(($(wc -l < "$headers/PosadkaApartPose.h")+1))"
"${CXX:-c++}" -std=c++20 -pipe -O1 -UNDEBUG -I"$headers" -ITests -I"$src" "$old/Tests/WaveExport.cpp" -o "$old/WaveExport"
export PYTHONPATH="../tools/unreal:Content/Python:Tests:${PYTHONPATH:-}"
"${P35_BPY:-python}" Tests/WaveView.py "$data" "$utug" "$old" --width 728 --samples 8 --plan 9 835
font=${P35_FONT:-DejaVu-Sans}
{
    for frame in "$old/scene/t9-835.jpg" "$out/scene/t9-835.jpg"; do
        caption='После     /     Опора на бок и бедро'
        if [[ $frame == "$old/"* ]]; then caption='До     /     Ноги остаются в воздухе'; fi
        convert "$frame" -resize 560x -background '#151e28' -gravity southwest -splice 0x41 \
            -font "$font" -pointsize 18 -fill '#e8edea' -annotate +13+10 "$caption" miff:-
    done
} | montage miff:- -tile 2x1 -geometry +3+3 -background '#0b1014' miff:- |
    convert miff:- -background '#0b1014' -gravity north -splice 0x58 -gravity northwest \
        -font "$font" -pointsize 22 -fill '#ffd58f' -annotate +16+14 '09     /     ПАДЕНИЕ ЦАРЁВА     ·     6,96 с' \
        -gravity northeast -pointsize 17 -fill '#b9ccc9' -annotate +18+17 'Одна камера     ·     Blender 4.3 вне UE' \
        -sampling-factor 4:2:0 -quality 81 "$out/Settle.jpg"
