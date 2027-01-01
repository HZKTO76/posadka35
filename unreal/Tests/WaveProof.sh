#!/usr/bin/env bash
# Из unreal/ после Tests/Wave.sh. CSV и исходные PCM речи не изменяются.
set -euo pipefail
out=${1:?bash Tests/WaveProof.sh Saved/Wave [PosadkaData] [utug] [--pack]}
data=${2:-Content/PosadkaData}
utug=${3:-$data}
mapfile -t times < <(seq 0 8 1439)
if [[ ${4:-} != --pack ]]; then
    export PYTHONPATH="../tools/unreal:Content/Python:Tests:${PYTHONPATH:-}"
    viewWave() {
        "${P35_BPY:-python}" Tests/WaveView.py "$data" "$utug" "$out" "$@"
    }
    viewWave --width 448 --samples 3 --plan 7 "${times[@]}"
    viewWave --width 728 --samples 8 --plan 4 407 589 1110
    viewWave --width 728 --samples 8 --plan 5 943 1250
    viewWave --width 728 --samples 8 --plan 6 1320
    viewWave --width 728 --samples 8 --plan 7 203 475 569 681 775 853 1027 1355
fi
cd "$out"
font=${P35_FONT:-DejaVu-Sans}
tile() {
    convert "scene/t$1.jpg" -resize 610x256! -background '#151e28' -gravity southwest \
        -splice 0x41 -font "$font" -pointsize 18 -fill '#e8edea' -annotate +13+10 "$2" miff:-
}
{
    tile 4-407 '4    /    Не сдаваться'
    tile 4-1110 'Двое на мосту'
    tile 7-569 '04,74    /    Через перила'
    tile 7-853 'Утюг прыгает вслед'
    tile 5-943 '5    /    На поверхности только круги'
    tile 5-1250 'На мосту остаётся диск'
    tile 6-1320 '6    /    Царёв берёт вину на себя'
    tile 7-1027 '7    /    Перед разлукой'
} | montage miff:- -tile 2x4 -geometry +3+3 -background '#0b1014' miff:- |
    convert miff:- -background '#0b1014' -gravity north -splice 0x67 -gravity northwest \
        -font "$font" -pointsize 26 -fill '#ffd58f' -annotate +17+16 'ПОСАДКА 35     /     93     НА МОСТУ' \
        -gravity northeast -pointsize 18 -fill '#b9ccc9' -annotate +18+22 'Blender 4.3 · C++ и P35H · вне UE' \
        -sampling-factor 4:2:0 -quality 80 Wave.jpg

film=film
mkdir -p "$film"
i=0
for t in "${times[@]}"; do
    printf -v name '%03d' "$i"
    cp "scene/t7-$t.jpg" "$film/$name.jpg"
    i=$((i+1))
done
ffmpeg -nostdin -v error -y -framerate 15 -start_number 0 -i "$film/%03d.jpg" \
    -f s16le -ar 48000 -ac 2 -i audio/wave30.raw \
    -vf "pad=448:252:0:28:color=0x0c151d,drawtext=font=DejaVu\ Sans:text='ПОСАДКА 35    /    НА МОСТУ':x=12:y=9:fontsize=11:fontcolor=0xffd28d,drawtext=font=DejaVu\ Sans:text='Blender 4.3   ·   вне UE':x=w-tw-12:y=9:fontsize=11:fontcolor=0xccdcdf,drawtext=font=DejaVu\ Sans:text='07    /    Через перила':x=12:y=h-23:fontsize=13:fontcolor=0xf5eee7" \
    -c:a aac -b:a 56k -c:v libx264 -preset slow -crf 25 \
    -pix_fmt yuv420p -movflags +faststart -t 12 Swim.mp4
ffmpeg -nostdin -v error -xerror -i Swim.mp4 -f null -
ffprobe -v error -show_entries stream=codec_name,width,height,nb_frames,duration:format=size -of compact Swim.mp4
