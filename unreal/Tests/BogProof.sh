#!/usr/bin/env bash
# Из unreal/ после Bog.sh. Ни HUD, ни внешний рисунок поверх монитора не используются.
set -euo pipefail
out=${1:?bash Tests/BogProof.sh Saved/Bog [PosadkaData] [--pack]}
data=${2:-Content/PosadkaData}
mapfile -t times < <(seq 0 8 719)
if [[ ${3:-} != --pack ]]; then
    export PYTHONPATH="../tools/unreal:Content/Python:Tests:${PYTHONPATH:-}"
    view=("${P35_BPY:-python3}" Tests/BogView.py "$data" "$out")
    "${view[@]}" --width 448 --samples 3 --plan 44 "${times[@]}"
    "${view[@]}" --width 640 --samples 6 --plan 44 75 315 699
    for plan in 41 42 43; do
        "${view[@]}" --width 640 --samples 6 --plan "$plan" 699
    done
fi
cd "$out"
font=${P35_FONT:-DejaVu-Sans}
tile() {
    convert "scene/$1.jpg" -resize 476x200! -background '#111b25' -gravity southwest \
        -splice 0x36 -font "$font" -pointsize 16 -fill '#ecf1f6' -annotate +10+10 "$2" miff:-
}
{
    tile bog44-75 '00,63    Звук с площади'
    tile bog44-315 '02,63    Пустой бокс'
    tile bog41-699 '05,83    Не открывать линию'
    tile bog42-699 '05,83    Запись осталась в боксе'
    tile bog43-699 '05,83    Рома получил копию'
    tile bog44-699 '05,83    Рома переслал её адвокату'
} | montage miff:- -tile 2x3 -geometry +2+2 -background '#091017' miff:- |
    convert miff:- -background '#091017' -gravity north -splice 0x54 -gravity northwest \
        -font "$font" -pointsize 21 -fill '#f9cc8c' -annotate +12+14 'ПОСАДКА 35    /    93    БОЛОТО' \
        -gravity northeast -pointsize 16 -fill '#c9d9ef' -annotate +15+18 'Blender 4.3  ·  сцена C++  ·  вне UE' \
        -sampling-factor 4:2:0 -quality 81 Bog.jpg
mkdir -p film
i=0
for t in "${times[@]}"; do
    printf -v name '%03d' "$i"
    cp "scene/bog44-$t.jpg" "film/$name.jpg"
    i=$((i+1))
done
test "$i" -eq 90
test "$(wc -c < audio/bog44.raw)" -eq 1152000
ffmpeg -nostdin -v error -y -framerate 15 -start_number 0 -i "film/%03d.jpg" \
    -f s16le -ar 48000 -ac 2 -i audio/bog44.raw \
    -vf "scale=352:148:flags=lanczos,pad=352:198:0:24:color=0x091017,drawtext=font=DejaVu\ Sans:text='ПОСАДКА 35   /   93':x=9:y=8:fontsize=10:fontcolor=0xffd28d,drawtext=font=DejaVu\ Sans:text='Blender 4.3  ·  вне UE':x=w-tw-9:y=8:fontsize=10:fontcolor=0xccdcdf,drawtext=font=DejaVu\ Sans:text='Болото    /    Утюг открыл линию в бокс':x=(w-tw)/2:y=h-18:fontsize=11:fontcolor=0xf5eee7,setsar=1" \
    -c:a aac -b:a 48k -c:v libx264 -preset slow -crf 26 \
    -pix_fmt yuv420p -movflags +faststart -t 6 Bog.mp4
ffmpeg -nostdin -v error -xerror -i Bog.mp4 -f null -
ffprobe -v error -show_entries stream=codec_name,width,height,nb_frames,duration:format=size -of compact Bog.mp4
