#!/usr/bin/env bash
# Run from unreal/ after EncoreFingers.sh. Each comparison uses the same
# P35G matrices, camera and light rig. The source dub comes from #305.
set -euo pipefail
out=${1:?bash Tests/EncoreHandsClip.sh OUT GARAGE DATA UTUG WEAR BEFORE_WEAR}
garage=${2:?garage.p35}
data=${3:?PosadkaData}
utug=${4:?UtugData}
wear=${5:?WardrobeData}
before=${6:?Previous wardrobe data from 8197206}
export PYTHONPATH="../tools/unreal:Content/Python:Tests:${PYTHONPATH:-}"
export PYTHONDONTWRITEBYTECODE=1
mapfile -t shots < <(python3 -c 'for i in range(48,96): print(f"{(i+.5)/15:09.6f}")')
for side in Before After; do
    clothes=$wear
    if [[ $side == Before ]]; then clothes=$before; fi
    "${P35_BPY:-python3}" Tests/FirstView.py "$data" "$utug" "$garage" "$out/$side" "$clothes" \
        --scope --width 448 --threads 3 --samples 2 --encore-motion "$out/First$side" --fps 15 --only "${shots[@]}"
    for frame in {48..95}; do
        test -s "$out/$side/$(printf '%04d' "$frame").png"
    done
done

font=/usr/share/fonts/truetype/dejavu/DejaVuSans
ffmpeg -nostdin -v error -y -framerate 15 -start_number 48 -i "$out/Before/%04d.png" \
    -framerate 15 -start_number 48 -i "$out/After/%04d.png" -i Docs/Handoff/ActingBeats/OnTheBet.mp4 \
    -filter_complex_threads 1 -filter_complex "
    [0:v]hqdn3d=1:1:2:2,setsar=1[left];
    [1:v]hqdn3d=1:1:2:2,setsar=1[right];
    [left][right]hstack=inputs=2,pad=896:264:0:38:color=0x101922,
    drawbox=x=446:y=38:w=4:h=188:color=0x101922:t=fill,
    drawtext=fontfile=$font-Bold.ttf:text='До':fontsize=18:x=15:y=9:fontcolor=white,
    drawtext=fontfile=$font-Bold.ttf:text='После':fontsize=18:x=462:y=9:fontcolor=white,
    drawtext=fontfile=$font.ttf:text='«На спор»    /    Blender 4.3 Cycles вне UE':fontsize=15:x=w-tw-16:y=11:fontcolor=0xc5d5e2,
    drawtext=fontfile=$font-Bold.ttf:text='Утюг':fontsize=18:x=16:y=236:fontcolor=0xffd298,
    drawtext=fontfile=$font.ttf:text='Спор есть спор. Пою в ушках. А сведёт кто?':fontsize=19:x=90:y=236:fontcolor=white[v];
    [2:a]atrim=start=3.2:end=6.4,asetpts=PTS-STARTPTS[a]" \
    -map '[v]' -map '[a]' -t 3.2 -c:v libx264 -crf 25 -pix_fmt yuv420p -threads 3 -preset slow \
    -c:a aac -b:a 80k -ar 48000 -movflags +faststart "$out/Hands.mp4"
python3 - "$out/Hands.mp4" <<'PY'
from EncoreBoard import info
from pathlib import Path
import sys
path = Path(sys.argv[1])
s = info(path)
assert int(s['video']['nb_frames']) == 48
assert int(s['audio']['channels']) == 2 and int(s['audio']['sample_rate']) == 48000
assert all(abs(float(s[k]['duration'])-3.2) < .001 for k in ('video', 'audio'))
print(f'48 frames at 15 fps, stereo, {path.stat().st_size} bytes')
PY
