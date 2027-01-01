#!/usr/bin/env bash
# Сжатая проверка совпадения анимации с фоновым звуком из игры.
set -euo pipefail
d=${1:?scene}
out=${2:?Pier.mp4}
test "$(wc -c < "$d/pier.s16")" -eq 1382400
frames() {
    python3 -B - "$d" <<'PY'
from pathlib import Path
import sys
times = [start+i/15 for start in (9.1,20.1) for i in range(54)]
for t in times:
    sys.stdout.buffer.write((Path(sys.argv[1])/f't{t:.2f}.jpg').read_bytes())
PY
}
frames | ffmpeg -v error -y -framerate 15 -f image2pipe -vcodec mjpeg -i pipe:0 \
    -f s16le -ar 48000 -ac 2 -i "$d/pier.s16" \
    -vf "scale=480:-2,pad=480:260:0:24:color=0x0b1720,drawtext=font='DejaVu Sans':text='УТЮГ    Левой держу.':enable='between(t,1.025,3.6)':x=(w-tw)/2:y=232:fontsize=16:fontcolor=white,drawtext=font='DejaVu Sans':text='АНТОН    Я сам. Утюга бери!':enable='gte(t,4.6)':x=(w-tw)/2:y=232:fontsize=16:fontcolor=white,drawtext=font='DejaVu Sans':text='№75   /   Blender Cycles   /   Шумы C++ без речи   /   Вне UE':fontcolor=white:fontsize=12:x=8:y=5" \
    -c:v libx264 -threads 3 -crf 23 -pix_fmt yuv420p -c:a aac -b:a 64k -movflags +faststart "$out"
ffmpeg -v error -xerror -i "$out" -f null -
python3 -B - "$out" <<'PY'
import json, subprocess, sys
from pathlib import Path
tracks = json.loads(subprocess.check_output(["ffprobe","-v","error","-show_streams","-of","json",sys.argv[1]]))["streams"]
assert [t["codec_name"] for t in tracks] == ["h264", "aac"]
assert int(tracks[0]["nb_frames"]) == 108 and all(abs(float(t["duration"])-7.2)<.002 for t in tracks)
print("108 frames with stereo Foley", Path(sys.argv[1]).stat().st_size, "bytes")
PY
