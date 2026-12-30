#!/usr/bin/env bash
# From unreal/. Render 60 frames with RescueView.py --fps 15 --width 640.
# bash Tests/RescueClip.sh frames MixerRescue.wav Desk.mp4
set -euo pipefail
frames=${1:?Expected directory of RescueView PNGs}
sound=${2:?Expected MixerRescue.wav from Tests/FinaleAudio.cpp}
out=${3:?Expected output MP4}
for n in {0000..0059}; do test -s "$frames/$n.png" || { echo "Missing $n.png" >&2; exit 1; }; done

# Signal::Reply, Called=true. Frames are sampled at their midpoint.
# The mute at 13.66 belongs to frame 25. Captions sit outside the 2.39 gate.
v="scale=640:268,pad=640:360:0:46,setsar=1"
v+=",drawtext=font=DejaVu Sans:fontsize=14:fontcolor=0xFFD893:x=18:y=16:text='БПАН   /   Третий стул'"
v+=",drawtext=font=DejaVu Sans:fontsize=14:fontcolor=0xBDD3DE:x=w-tw-18:y=16:text='Cycles · вне UE'"
line="drawtext=font=DejaVu Sans:fontsize=18:fontcolor=white:x=(w-tw)/2:y=328"
v+=",$line:enable='lt(n,25)':text='Каспер    Вижу, Царёв. Красный!'"
v+=",$line:enable='gte(n,25)':text='Каспер    Грома снял. Допевай!'"
v+=",format=yuv420p"

mkdir -p "$(dirname "$out")"
work=$(mktemp -d "$(dirname "$out")/.desk.XXXXXXXX")
trap 'rm -f "$work"/pass-0.log{,.mbtree} "$work"/Desk.mp4; rmdir "$work"' EXIT
common=(-v error -xerror -framerate 15 -start_number 0 -i "$frames/%04d.png")
codec=(-t 4 -vf "$v" -c:v libx264 -preset slow -threads 2 -b:v 288k -passlogfile "$work/pass")
ffmpeg "${common[@]}" "${codec[@]}" -pass 1 -an -f null -
ffmpeg "${common[@]}" -ss 12 -i "$sound" "${codec[@]}" -pass 2 -c:a aac -b:a 72k -movflags +faststart "$work/Desk.mp4"
test "$(wc -c < "$work/Desk.mp4")" -lt 200000
ffprobe -v error -show_entries stream=codec_name,width,height,channels,duration,nb_frames -of csv "$work/Desk.mp4"
mv "$work/Desk.mp4" "$out"
