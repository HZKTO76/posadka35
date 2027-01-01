#!/usr/bin/env bash
# №80. Непрерывный отрезок 20,0–32,6 с. Реплики на нижнем поле берём из тактов C++.
set -euo pipefail
d=${1:?scene}
out=${2:?Reel.mp4}
[[ $out == /* ]] || out="$PWD/$out"
cd "$d"
test "$(wc -c < reel.s16)" -eq 2419200
frames() {
    python3 -B - <<'PY'
from pathlib import Path
import sys
for i in range(189):
    sys.stdout.buffer.write(Path(f't{20+i/15:.2f}.jpg').read_bytes())
PY
}
labels=$(python3 -B - <<'CUES'
import csv
from itertools import groupby
from pathlib import Path
with open('plan9.csv', encoding='utf-8-sig', newline='') as f:
    plan = list(csv.DictReader(f))
ticks = [2400+8*i for i in range(189)]
def text(tick):
    row = plan[tick]
    assert int(row['tick']) == tick and int(row['pick']) == 3
    assert int(row['stub']) and int(row['caught'])
    if 2760 <= tick < 3192:
        assert not row['line'] and int(row['shot']) == (tick > 2928)
        return 'Снимок сохранён' if int(row['shot']) else ''
    assert row['speaker'] and row['line']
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
assert windows == [(0,45), (67,99), (99,144), (144,189)], windows
CUES
)
frames | ffmpeg -v error -y -framerate 15 -f image2pipe -vcodec mjpeg -i pipe:0 \
    -f s16le -ar 48000 -ac 2 -i reel.s16 \
    -vf "scale=480:-2,pad=480:260:0:24:color=0x0b1720,${labels}drawtext=font='DejaVu Sans':text='№80   /   Blender Cycles   /   Шумы C++ без речи   /   Вне UE':fontcolor=white:fontsize=12:x=8:y=5" \
    -c:v libx264 -threads 3 -crf 23 -pix_fmt yuv420p -c:a aac -b:a 64k -movflags +faststart "$out"
ffmpeg -v error -xerror -i "$out" -f null -
python3 -B - "$out" <<'PY'
import json, subprocess, sys
from pathlib import Path
tracks = json.loads(subprocess.check_output(["ffprobe","-v","error","-show_streams","-of","json",sys.argv[1]]))["streams"]
assert [t["codec_name"] for t in tracks] == ["h264", "aac"]
assert int(tracks[0]["nb_frames"]) == 189 and all(abs(float(t["duration"])-12.6)<.002 for t in tracks)
print("189 frames with stereo Foley", Path(sys.argv[1]).stat().st_size, "bytes")
PY
