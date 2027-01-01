#!/usr/bin/env bash
# Из unreal/ после Tests/Stairs.sh. CSV и исходные PCM речи не изменяются.
set -euo pipefail
out=${1:?bash Tests/StairsProof.sh Saved/Stairs [PosadkaData] [utug] [--pack]}
data=${2:-Content/PosadkaData}
utug=${3:-$data}
mapfile -t times < <(seq 0 8 1079)
if [[ ${4:-} != --pack ]]; then
    export PYTHONPATH="../tools/unreal:Content/Python:Tests:${PYTHONPATH:-}"
    viewStairs() {
        "${P35_BPY:-python}" Tests/StairsView.py "$data" "$utug" "$out" "$@"
    }
    viewStairs --width 448 --samples 3 --plan 2 "${times[@]}"
    viewStairs --width 728 --samples 8 --plan 1 26 132 251 426 555 606 745 1000
    viewStairs --width 728 --samples 8 --plan 2 412 989
    viewStairs --width 728 --samples 8 --plan 3 640 816
fi
cd "$out"
font=${P35_FONT:-DejaVu-Sans}
tile() {
    convert "scene/t$1.jpg" -resize 610x256! -background '#151e28' -gravity southwest \
        -splice 0x41 -font "$font" -pointsize 18 -fill '#e8edea' -annotate +13+10 "$2" miff:-
}
{
    tile 1-26 '00,22     Диск в руках Царёва'
    tile 1-132 '01,10     Диск на мокрой плите'
    tile 1-426 '1    /    Друзья поднимают руки'
    tile 1-555 '04,63     Витя нарушает слово'
    tile 2-412 '2    /    Царёв выходит один'
    tile 2-989 '08,24     Утюг остаётся у двери'
    tile 3-640 '3    /    Утюг прикрывает Царёва'
    tile 3-816 '06,80     Диск остаётся между ними'
} | montage miff:- -tile 2x4 -geometry +3+3 -background '#0b1014' miff:- |
    convert miff:- -background '#0b1014' -gravity north -splice 0x67 -gravity northwest \
        -font "$font" -pointsize 26 -fill '#ffd58f' -annotate +17+16 'ПОСАДКА 35     /     93     У БАШНИ' \
        -gravity northeast -pointsize 18 -fill '#b9ccc9' -annotate +18+22 'Blender 4.3 · C++ и P35H · вне UE' \
        -sampling-factor 4:2:0 -quality 80 Stairs.jpg

film=film
mkdir -p "$film"
i=0
for t in "${times[@]}"; do
    printf -v name '%03d' "$i"
    cp "scene/t2-$t.jpg" "$film/$name.jpg"
    i=$((i+1))
done
ffmpeg -nostdin -v error -y -framerate 15 -start_number 0 -i "$film/%03d.jpg" \
    -f s16le -ar 48000 -ac 2 -i audio/stairs25.raw \
    -vf "pad=448:252:0:28:color=0x0c151d,drawtext=font=DejaVu\ Sans:text='ПОСАДКА 35    /    У БАШНИ':x=12:y=9:fontsize=11:fontcolor=0xffd28d,drawtext=font=DejaVu\ Sans:text='Blender 4.3   ·   вне UE':x=w-tw-12:y=9:fontsize=11:fontcolor=0xccdcdf,drawtext=font=DejaVu\ Sans:text='02    /    Царёв выходит один':x=12:y=h-23:fontsize=13:fontcolor=0xf5eee7" \
    -c:a aac -b:a 56k -c:v libx264 -preset slow -crf 25 \
    -pix_fmt yuv420p -movflags +faststart -t 9 Alone.mp4
ffmpeg -nostdin -v error -xerror -i Alone.mp4 -f null -
ffprobe -v error -show_entries stream=codec_name,width,height,nb_frames,duration:format=size -of compact Alone.mp4
