#!/usr/bin/env bash
# Из unreal/ после Shore.sh. Ролик и лист сравнения — внешний рендер, без HUD игры.
set -euo pipefail
out=${1:?bash Tests/ShoreProof.sh Saved/Shore [PosadkaData] [utug] [--pack]}
data=${2:-Content/PosadkaData}
utug=${3:-$data}
mapfile -t times < <(seq 0 8 719)
if [[ ${4:-} != --pack ]]; then
    export PYTHONPATH="../tools/unreal:Content/Python:Tests:${PYTHONPATH:-}"
    view=("${P35_BPY:-python3}" Tests/WaveView.py "$data" "$utug" "$out" --plan 6)
    "${view[@]}" --width 448 --samples 3 --shore shore "${times[@]}"
    "${view[@]}" --width 640 --samples 6 --shore shore 127 230 381 403 465 550 638
    "${view[@]}" --width 640 --samples 6 --shore quiet 381 465 550 638
    "${view[@]}" --width 640 --samples 6 --shore echo 631 638 661 682
fi
cd "$out"
font=${P35_FONT:-DejaVu-Sans}
tile() {
    convert "scene/$1.jpg" -resize 476x200! -background '#111b25' -gravity southwest \
        -splice 0x36 -font "$font" -pointsize 16 -fill '#ecf1f6' -annotate +10+10 "$2" miff:-
}
{
    tile shore6-127 '01,06    Утюг у причала'
    tile shore6-230 '01,92    Решение за игроком'
    tile quiet6-381 '03,18    Затаиться'
    tile shore6-381 '03,18    Дать знак'
    tile quiet6-550 '04,58    Царёв в тишине'
    tile shore6-550 '04,58    Царёв услышал стук'
    tile shore6-638 '05,32    Обычный сигнал'
    tile echo6-638 '05,32    Вспомнил два удара из №91'
} | montage miff:- -tile 2x4 -geometry +2+2 -background '#091017' miff:- |
    convert miff:- -background '#091017' -gravity north -splice 0x54 -gravity northwest \
        -font "$font" -pointsize 21 -fill '#f9cc8c' -annotate +12+14 'ПОСАДКА 35    /    93    НА БЕРЕГУ' \
        -gravity northeast -pointsize 16 -fill '#c9d9ef' -annotate +15+18 'Blender 4.3  ·  C++ и P35H  ·  вне UE' \
        -sampling-factor 4:2:0 -quality 81 Shore.jpg
mkdir -p film
i=0
for t in "${times[@]}"; do
    printf -v name '%03d' "$i"
    cp "scene/shore6-$t.jpg" "film/$name.jpg"
    i=$((i+1))
done
test "$i" -eq 90
test "$(wc -c < audio/shore1.raw)" -eq 1152000
ffmpeg -nostdin -v error -y -framerate 15 -start_number 0 -i "film/%03d.jpg" \
    -f s16le -ar 48000 -ac 2 -i audio/shore1.raw \
    -vf "scale=352:148:flags=lanczos,pad=352:198:0:24:color=0x091017,drawtext=font=DejaVu\ Sans:text='ПОСАДКА 35   /   93':x=9:y=8:fontsize=10:fontcolor=0xffd28d,drawtext=font=DejaVu\ Sans:text='Blender 4.3  ·  вне UE':x=w-tw-9:y=8:fontsize=10:fontcolor=0xccdcdf,drawtext=font=DejaVu\ Sans:text='E    Дать знак Царёву':x=(w-tw)/2:y=h-18:fontsize=11:fontcolor=0xf5eee7:enable='between(t,0.4,1.3)',drawtext=font=DejaVu\ Sans:text='Два удара по настилу':x=(w-tw)/2:y=h-18:fontsize=11:fontcolor=0x84efcf:enable='gt(t,1.3)*lte(t,2.6)',setsar=1" \
    -c:a aac -b:a 48k -c:v libx264 -preset slow -crf 26 \
    -pix_fmt yuv420p -movflags +faststart -t 6 Shore.mp4
ffmpeg -nostdin -v error -xerror -i Shore.mp4 -f null -
ffprobe -v error -show_entries stream=codec_name,width,height,nb_frames,duration:format=size -of compact Shore.mp4
