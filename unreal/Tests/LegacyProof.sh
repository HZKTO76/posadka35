#!/usr/bin/env bash
# Из unreal/. Подготовка геометрии и звука в Tests/Legacy.sh.
set -euo pipefail
out=${1:?bash Tests/LegacyProof.sh Saved/Legacy [PosadkaData] [--pack]}
data=${2:-Content/PosadkaData}
if [[ ${3:-} != --pack ]]; then
    export PYTHONPATH="../tools/unreal:Content/Python:Tests:${PYTHONPATH:-}"
    "${P35_BPY:-python3}" Tests/LegacyView.py "$data" "$out" --lens 320 --width 576 --samples 12 217 499
    "${P35_BPY:-python3}" Tests/LegacyView.py "$data" "$out"
fi
cd "$out"
font='drawtext=font=DejaVu Sans'
ffmpeg -v error -nostdin -y -i scene/still217.jpg -i scene/still499.jpg \
    -filter_complex "[0:v]pad=576:274:0:32:color=0x101922[a];[1:v]pad=576:274:0:32:color=0x101922[b];[a][b]vstack,$font:text='НА ПОДЪЁМНИКЕ    /    1,81 с':x=13:y=10:fontsize=13:fontcolor=0xffd28d,$font:text='ПОСЛЕ ОСТАНОВКИ    /    4,16 с':x=13:y=284:fontsize=13:fontcolor=0x83e5cf,$font:text='Blender 4.3   ·   одна камера   ·   вне UE':x=w-tw-13:y=10:fontsize=12:fontcolor=0xc2d5e4" \
    -frames:v 1 -q:v 3 Lift.jpg
test "$(wc -c <legacy52.raw)" -eq 1152000
# Выбираем каждый пятый тик C++ без повторов на границе монтажных планов.
for tick in $(seq 0 5 715); do
    printf -v frame 'scene/take%03d.jpg' "$tick"
    test -s "$frame"
    cat "$frame"
done | ffmpeg -v error -y -f image2pipe -framerate 24 -vcodec mjpeg -i pipe:0 \
    -f s16le -ar 48000 -ac 2 -i legacy52.raw \
    -vf "pad=480:270:0:34:color=0x101922,$font:text='ПОСАДКА 35    /    93':x=13:y=11:fontsize=12:fontcolor=0xffd28d,$font:text='Blender 4.3   ·   вне UE':x=w-tw-13:y=11:fontsize=12:fontcolor=0xc2d5e4,$font:text='ПОСЛЕДНИЙ ВЗНОС':x=(w-tw)/2:y=h-23:fontsize=13:fontcolor=0xf5eee7,setsar=1" \
    -c:v libx264 -crf 25 -pix_fmt yuv420p -preset veryslow -c:a aac -b:a 56k -movflags +faststart Legacy.mp4
ffmpeg -v error -xerror -i Legacy.mp4 -f null -
ffprobe -v error -show_entries stream=codec_name,width,height,nb_frames,duration:format=size -of compact Legacy.mp4
test "$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 Legacy.mp4)" = 144
