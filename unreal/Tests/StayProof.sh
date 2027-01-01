#!/usr/bin/env bash
# Запуск из unreal/ после Stay.sh. Кадры из C++ и P35H, без имитации интерфейса UE.
set -euo pipefail
out=${1:?bash Tests/StayProof.sh Saved/Stay [PosadkaData] [UtugBake] [--pack]}
data=${2:-Content/PosadkaData}
utug=${3:-$data}
mapfile -t times < <(seq 0 8 1079)
if [[ ${4:-} != --pack ]]; then
    export PYTHONPATH="../tools/unreal:Content/Python:Tests:${PYTHONPATH:-}"
    view=("${P35_BPY:-python3}" Tests/StayView.py "$data" "$utug" "$out")
    "${view[@]}" --width 416 --samples 2 --plan 48 "${times[@]}"
    "${view[@]}" --width 624 --samples 5 --plan 48 39 181 363 468 606 685 754 851 938 1063
    for plan in 46 47; do
        "${view[@]}" --width 624 --samples 5 --plan "$plan" 685
    done
fi
cd "$out"
font=${P35_FONT:-DejaVu-Sans}
tile() {
    convert "scene/$1.jpg" -resize 476x200! -background '#111b25' -gravity southwest \
        -splice 0x36 -font "$font" -pointsize 16 -fill '#ecf1f6' -annotate +10+10 "$2" miff:-
}
{
    tile stay48-39 '00,33    Месяц спустя'
    tile stay48-181 '01,51    Заказ'
    tile stay48-363 '03,03    Утюг решается'
    tile stay48-468 '03,90    Касание экрана'
    tile stay46-685 '05,71    Не оставлять адрес'
    tile stay47-685 '05,71    Оставить маршрут в гараже'
    tile stay48-754 '06,28    Место Царёва'
    tile stay48-851 '07,09    Если Рома предупреждён в №86'
    tile stay48-938 '07,82    Фары за воротами'
    tile stay48-1063 '08,86    Сигнал с улицы'
} | montage miff:- -tile 2x5 -geometry +2+2 -background '#091017' miff:- |
    convert miff:- -background '#091017' -gravity north -splice 0x54 -gravity northwest \
        -font "$font" -pointsize 21 -fill '#f9cc8c' -annotate +12+14 'ПОСАДКА 35    /    93    ЖЕРТВА ЦАРЁВА' \
        -gravity northeast -pointsize 16 -fill '#c9d9ef' -annotate +15+18 'Blender 4.3  ·  C++ и P35H  ·  вне UE' \
        -sampling-factor 4:2:0 -quality 78 Stay.jpg
mkdir -p film
i=0
for t in "${times[@]}"; do
    printf -v name '%03d' "$i"
    cp "scene/stay48-$t.jpg" "film/$name.jpg"
    i=$((i+1))
done
test "$i" -eq 135
test "$(wc -c < audio/stay45.raw)" -eq 576000
test "$(wc -c < audio/stay48.raw)" -eq 1152000
# Склейка двух чистых игровых очередей, без времени ожидания аудиоустройства.
cat audio/stay45.raw audio/stay48.raw |
    ffmpeg -nostdin -v error -y -framerate 15 -start_number 0 -i "film/%03d.jpg" \
        -f s16le -ar 48000 -ac 2 -i pipe:0 \
        -vf "scale=384:160:flags=lanczos,pad=384:216:0:28:color=0x091017,drawtext=font=DejaVu\ Sans:text='ПОСАДКА 35   /   93':x=9:y=8:fontsize=11:fontcolor=0xffd28d,drawtext=font=DejaVu\ Sans:text='Blender 4.3  ·  вне UE':x=w-tw-9:y=8:fontsize=11:fontcolor=0xccdcdf,drawtext=font=DejaVu\ Sans:text='Месяц спустя   /   Харовск':x=(w-tw)/2:y=h-19:fontsize=12:fontcolor=0xf5eee7:enable='lt(t,0.95)',drawtext=font=DejaVu\ Sans:text='Утюг    /    Отправить маршрут Роме':x=(w-tw)/2:y=h-19:fontsize=12:fontcolor=0x84efcf:enable='between(t,0.95,2.55)',setsar=1" \
        -c:a aac -b:a 48k -c:v libx264 -preset slow -crf 26 \
        -pix_fmt yuv420p -movflags +faststart -t 9 Stay.mp4
ffmpeg -nostdin -v error -xerror -i Stay.mp4 -f null -
ffprobe -v error -show_entries stream=codec_name,width,height,nb_frames,duration:format=size -of compact Stay.mp4
