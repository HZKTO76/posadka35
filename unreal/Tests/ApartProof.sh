#!/usr/bin/env bash
# Из unreal/ после Tests/Apart.sh. CSV и исходные PCM речи не изменяются.
set -euo pipefail
out=${1:?bash Tests/ApartProof.sh Saved/Apart [PosadkaData] [utug] [--pack]}
data=${2:-Content/PosadkaData}
utug=${3:-$data}
mapfile -t times < <(seq 0 8 1079)
if [[ ${4:-} != --pack ]]; then
    export PYTHONPATH="../tools/unreal:Content/Python:Tests:${PYTHONPATH:-}"
    viewWave() {
        "${P35_BPY:-python}" Tests/WaveView.py "$data" "$utug" "$out" "$@"
    }
    viewWave --width 448 --samples 3 --plan 9 "${times[@]}"
    viewWave --width 728 --samples 8 --tower --plan 8 204 424 688 974
    viewWave --width 728 --samples 8 --plan 8 650
    viewWave --width 728 --samples 8 --tower --plan 9 327 717
    viewWave --width 728 --samples 8 --tower --plan 10 271 434 573 984
    viewWave --width 728 --samples 8 --plan 10 813
    viewWave --width 728 --samples 8 --plan 9 303 521 589 653 769 835 1031
fi
cd "$out"
font=${P35_FONT:-DejaVu-Sans}
tile() {
    convert "scene/$1.jpg" -resize 610x256! -background '#151e28' -gravity southwest \
        -splice 0x41 -font "$font" -pointsize 18 -fill '#e8edea' -annotate +13+10 "$2" miff:-
}
{
    tile tower8-204 '8   /   «А ты и не оглядывайся»'
    tile tower8-688 'Утюг остаётся у двери'
    tile t9-303 '9   /   «Они смотрят на меня»'
    tile t9-589 'Выстрел у моста'
    tile t9-653 'Последний взгляд Утюга'
    tile t9-835 'Царёв прикрывает друга'
    tile tower10-271 '10   /   «Запасной под ковриком»'
    tile tower10-984 'Две дороги'
} | montage miff:- -tile 2x4 -geometry +3+3 -background '#0b1014' miff:- |
    convert miff:- -background '#0b1014' -gravity north -splice 0x67 -gravity northwest \
        -font "$font" -pointsize 26 -fill '#ffd58f' -annotate +17+16 'ПОСАДКА 35     /     93     ПОРОЗНЬ' \
        -gravity northeast -pointsize 18 -fill '#b9ccc9' -annotate +18+22 'Blender 4.3 · C++ и P35H · вне UE' \
        -sampling-factor 4:2:0 -quality 80 Apart.jpg

film=film
mkdir -p "$film"
i=0
for t in "${times[@]}"; do
    printf -v name '%03d' "$i"
    cp "scene/t9-$t.jpg" "$film/$name.jpg"
    i=$((i+1))
done
ffmpeg -nostdin -v error -y -framerate 15 -start_number 0 -i "$film/%03d.jpg" \
    -f s16le -ar 48000 -ac 2 -i audio/apart35.raw \
    -vf "pad=448:252:0:28:color=0x0c151d,drawtext=font=DejaVu\ Sans:text='ПОСАДКА 35    /    ПОРОЗНЬ':x=12:y=9:fontsize=11:fontcolor=0xffd28d,drawtext=font=DejaVu\ Sans:text='Blender 4.3   ·   вне UE':x=w-tw-12:y=9:fontsize=11:fontcolor=0xccdcdf,drawtext=font=DejaVu\ Sans:text='09    /    Прикрыть друга':x=12:y=h-23:fontsize=13:fontcolor=0xf5eee7" \
    -c:a aac -b:a 56k -c:v libx264 -preset slow -crf 25 \
    -pix_fmt yuv420p -movflags +faststart -t 9 Cover.mp4
ffmpeg -nostdin -v error -xerror -i Cover.mp4 -f null -
ffprobe -v error -show_entries stream=codec_name,width,height,nb_frames,duration:format=size -of compact Cover.mp4
