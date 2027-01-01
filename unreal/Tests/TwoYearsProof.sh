#!/usr/bin/env bash
# Из unreal/ после TwoYears.sh. Рендер Blender из экспорта UE-логики и P35H.
set -euo pipefail
out=${1:?bash Tests/TwoYearsProof.sh Saved/TwoYears [PosadkaData] [utug] [--pack]}
data=${2:-Content/PosadkaData}
utug=${3:-$data}
mapfile -t times < <(seq 0 8 1439)
if [[ ${4:-} != --pack ]]; then
    export PYTHONPATH="../tools/unreal:Content/Python:Tests:${PYTHONPATH:-}"
    view=("${P35_BPY:-python}" Tests/WaveView.py "$data" "$utug" "$out" --plan 7 --years)
    "${view[@]}" --width 720 --samples 7 150 322 457 623 764 893 1036 1235 1400
    "${view[@]}" --width 448 --samples 3 "${times[@]}"
fi
cd "$out"
font=${P35_FONT:-DejaVu-Sans}
tile() {
    convert "scene/years7-$1.jpg" -resize 544x228! -background '#171f27' -gravity southwest \
        -splice 0x38 -font "$font" -pointsize 17 -fill '#ebeee6' -annotate +12+10 "$2" miff:-
}
{
    tile 150 '01,25     Царёв у проходной'
    tile 457 '03,81     Утюг ждёт у машины'
    tile 623 '05,19     Узнал'
    tile 764 '06,37     Встреча'
    tile 893 '07,44     Старое приветствие'
    tile 1036 '08,63     После паузы'
    tile 1235 '10,29     Щелчок замка'
    tile 1400 '11,67     Снова вместе'
} | montage miff:- -tile 2x4 -geometry +3+3 -background '#0b1117' miff:- |
    convert miff:- -background '#0b1117' -gravity north -splice 0x60 -gravity northwest \
        -font "$font" -pointsize 23 -fill '#ffd58f' -annotate +16+15 'ПОСАДКА 35     /     93     ДВА ГОДА СПУСТЯ' \
        -gravity northeast -pointsize 17 -fill '#bfcece' -annotate +17+19 'Blender 4.3 · C++ и P35H · вне UE' \
        -sampling-factor 4:2:0 -quality 80 Years.jpg
montage scene/years7-{893,1235}.jpg -tile 1x2 -geometry 532x+0+2 -background '#141a22' miff:- |
    convert miff:- -background '#141a22' -gravity north -splice 0x36 -gravity northwest \
        -font "$font" -pointsize 15 -fill '#ffd58f' -annotate +11+10 'Два года спустя' \
        -gravity northeast -fill '#bfcece' -annotate +11+10 'Blender 4.3  ·  вне UE' \
        -sampling-factor 4:2:0 -quality 78 Return.jpg
mkdir -p film
i=0
for t in "${times[@]}"; do
    printf -v name '%03d' "$i"
    cp "scene/years7-$t.jpg" "film/$name.jpg"
    i=$((i+1))
done
test "$i" -eq 180
test "$(wc -c < audio/gate37.raw)" -eq 2304000
ffmpeg -nostdin -v error -y -framerate 15 -start_number 0 -i "film/%03d.jpg" \
    -f s16le -ar 48000 -ac 2 -i audio/gate37.raw \
    -vf "scale=352:148:flags=lanczos,pad=352:198:0:24:color=0x0c151d,drawtext=font=DejaVu\ Sans:text='ПОСАДКА 35   /   93':x=9:y=8:fontsize=10:fontcolor=0xffd28d,drawtext=font=DejaVu\ Sans:text='Blender 4.3  ·  вне UE':x=w-tw-9:y=8:fontsize=10:fontcolor=0xccdcdf,drawtext=font=DejaVu\ Sans:text='ДВА ГОДА СПУСТЯ':x=(w-tw)/2:y=h-18:fontsize=11:fontcolor=0xf5eee7:enable='lt(t,2.6)',setsar=1" \
    -c:a aac -b:a 48k -c:v libx264 -preset slow -crf 27 \
    -pix_fmt yuv420p -movflags +faststart -t 12 Years.mp4
ffmpeg -nostdin -v error -xerror -i Years.mp4 -f null -
ffprobe -v error -show_entries stream=codec_name,width,height,nb_frames,duration:format=size -of compact Years.mp4
