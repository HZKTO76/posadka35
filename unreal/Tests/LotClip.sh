#!/usr/bin/env bash
# Сжатая проверка совпадения анимации с фоновым звуком из игры.
set -euo pipefail
d=${1:?scene}
out=${2:?Lot.mp4}
[[ $out == /* ]] || out="$PWD/$out"
cd "$d"
test "$(wc -c < lot.s16)" -eq 2380800
frames() {
    python3 -B - <<'PY'
from pathlib import Path
import sys
times = [start+i/15 for start,n in ((8.4,42),(14.,66),(21.,78)) for i in range(n)]
for t in times:
    sys.stdout.buffer.write(Path(f't{t:.2f}.jpg').read_bytes())
PY
}
# Берём субтитры из тех же тактов C++, что и позы в рендере.
# Кадры 42 и 108 открывают признание и повтор Вики.
labels=$(python3 -B - <<'CUES'
import csv
from itertools import groupby
from pathlib import Path
with open('plan3.csv', encoding='utf-8-sig', newline='') as f:
    plan = list(csv.DictReader(f))
ticks = [start+8*i for start,n in ((1008,42),(1680,66),(2520,78)) for i in range(n)]
def text(tick):
    row = plan[tick]
    assert int(row['tick']) == tick
    if row['cut'] == '682':
        if row['muted'] == '1':
            return 'Без звука'
        if float(row['window']) == 0.:
            return 'Телефон Царёва'
    if not row['speaker']:
        return row['line']
    return row['speaker']+'    '+row['line']
first = 0
windows = []
for line, group in groupby(ticks, key=text):
    end = first + len(list(group))
    if line:
        windows.append((first, end))
        name = f'cue{first}.txt'
        Path(name).write_text(line, encoding='utf-8')
        print(f"drawtext=font='DejaVu Sans':textfile={name}:expansion=none:"
              f"enable='between(n,{first},{end-1})':x=(w-tw)/2:y=232:fontsize=16:fontcolor=white,", end='')
    first = end
assert windows == [(0,15), (15,19), (19,42), (42,84), (84,108), (108,150), (150,186)], windows
CUES
)
frames | ffmpeg -v error -y -framerate 15 -f image2pipe -vcodec mjpeg -i pipe:0 \
    -f s16le -ar 48000 -ac 2 -i lot.s16 \
    -vf "scale=480:-2,pad=480:260:0:24:color=0x0b1720,${labels}drawtext=font='DejaVu Sans':text='№77   /   Blender Cycles   /   Шумы C++ без речи   /   Вне UE':fontcolor=white:fontsize=12:x=8:y=5" \
    -c:v libx264 -threads 3 -crf 23 -pix_fmt yuv420p -c:a aac -b:a 64k -movflags +faststart "$out"
ffmpeg -v error -xerror -i "$out" -f null -
python3 -B - "$out" <<'PY'
import json, subprocess, sys
from pathlib import Path
tracks = json.loads(subprocess.check_output(["ffprobe","-v","error","-show_streams","-of","json",sys.argv[1]]))["streams"]
assert [t["codec_name"] for t in tracks] == ["h264", "aac"]
assert int(tracks[0]["nb_frames"]) == 186 and all(abs(float(t["duration"])-12.4)<.002 for t in tracks)
print("186 frames with stereo Foley", Path(sys.argv[1]).stat().st_size, "bytes")
PY
