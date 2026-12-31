#!/usr/bin/env bash
# Сжатая проверка совпадения анимации с фоновым звуком из игры.
set -euo pipefail
d=${1:?scene}
out=${2:?Apron.mp4}
test "$(wc -c < "$d/apron.s16")" -eq 1267200
frames() {
    python3 -B - "$d" <<'PY'
from pathlib import Path
import sys
times = [s+i/20 for s,n in [(8,48),(18,24),(21.6,30),(38.85,30)] for i in range(n)]
for t in times:
    sys.stdout.buffer.write((Path(sys.argv[1])/f't{t:.2f}.jpg').read_bytes())
PY
}
frames | ffmpeg -v error -y -framerate 20 -f image2pipe -vcodec mjpeg -i pipe:0 \
    -f s16le -ar 48000 -ac 2 -i "$d/apron.s16" \
    -vf "scale=480:-2,drawtext=font='DejaVu Sans':text='№73   /   Blender Cycles   /   r02 + шумы C++   /   Вне UE':fontcolor=white:fontsize=12:x=8:y=h-21:box=1:boxcolor=black@0.55:boxborderw=3" \
    -c:v libx264 -threads 3 -crf 23 -pix_fmt yuv420p -c:a aac -b:a 64k -movflags +faststart "$out"
ffmpeg -v error -xerror -i "$out" -f null -
python3 -B - "$out" <<'PY'
import json, subprocess, sys
from pathlib import Path
tracks = json.loads(subprocess.check_output(["ffprobe","-v","error","-show_streams","-of","json",sys.argv[1]]))["streams"]
assert [t["codec_name"] for t in tracks] == ["h264", "aac"]
assert int(tracks[0]["nb_frames"]) == 132 and all(abs(float(t["duration"])-6.6)<.002 for t in tracks)
print("132 frames with stereo Foley", Path(sys.argv[1]).stat().st_size, "bytes")
PY
