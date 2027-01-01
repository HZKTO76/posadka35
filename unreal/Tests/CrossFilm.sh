#!/usr/bin/env bash
# После Cross.sh. Шесть секунд в реальном времени из плана 6.
# Выбор «Уходить с моста вплавь». Экспорт C++, Blender 4.3, без UE.
set -euo pipefail
out=${1:?bash Tests/CrossFilm.sh Saved/Cross [Content/PosadkaData] [utug]}
data=${2:-Content/PosadkaData}
utug=${3:-$data}
dir="$out/bridge/scene"
film="$out/river"
mkdir -p "$film"
python3 - "$out" <<'PY'
import csv
import json
from pathlib import Path
import sys

out = Path(sys.argv[1])
film = out/'river'
lines = json.loads(Path('Docs/Handoff/Summit/lines93.json').read_text())
lookup = {r['key']: r for r in lines}
with (out/'plan6.csv').open() as source:
    rows = list(csv.DictReader(source))
first = next(i for i, r in enumerate(rows) if r['voice'] == 'm93_end_water')
answer = rows[first:first+720]
assert len(answer) == 720
assert [r['tick'] for r in answer] == [str(first+i) for i in range(720)]
speakers = {'Utug': 'Утюг', 'Tsarev': 'Царёв'}
captions = []
for n in (0, 1):
    slot = answer[360*n:360*n+360]
    key = slot[0]['voice']
    text = lookup[key]
    end = int(text['limit_ms'])*120//1000
    assert end == 324 and all(r['voice'] == (key if i < end else '') for i, r in enumerate(slot))
    label = speakers[text['speaker']] + '    ' + text['text']
    captions.append(f'{n+1}\n00:00:0{3*n},000 --> 00:00:0{3*n+2},700\n{label}\n\n')
(film/'speech.srt').write_text(''.join(captions))
(film/'times.txt').write_text(''.join(f"{int(r['tick'])/120:.2f}\n" for r in answer[::8]))
PY
mapfile -t times < "$film/times.txt"
export PYTHONPATH="../tools/unreal:Content/Python:Tests${PYTHONPATH:+:$PYTHONPATH}"
"${P35_BPY:-python3}" Tests/StarletView.py "$data" "$dir" "$utug" \
    --summit 6 --threads 4 --width 448 --samples 4 --times "${times[@]}"
# Сжатие только для внешнего просмотра. Реплики в кадре взяты из листа.
i=0
for t in "${times[@]}"; do
    printf -v name '%03d' "$i"
    cp "$dir/t$t.jpg" "$film/$name.jpg"
    i=$((i+1))
done
cd "$film"
ffmpeg -nostdin -v error -y -framerate 15 -start_number 0 -i '%03d.jpg' \
    -f s16le -ar 48000 -ac 2 -i ../audio/cross23.raw \
    -vf "pad=448:252:0:28:color=0x0c151d,drawtext=font=DejaVu\ Sans:text='ПОСАДКА 35    /    МОСТ':x=12:y=9:fontsize=11:fontcolor=0xffd28d,drawtext=font=DejaVu\ Sans:text='Blender 4.3   ·   вне UE':x=w-tw-12:y=9:fontsize=11:fontcolor=0xccdcdf,subtitles=speech.srt:force_style='FontName=DejaVu Sans,FontSize=19,MarginV=9,Shadow=0,Outline=0,PrimaryColour=&H00F6F8FC'" \
    -af 'volume=15dB' -c:a aac -b:a 48k -c:v libx264 -preset slow -crf 27 \
    -pix_fmt yuv420p -movflags +faststart -t 6 ../River.mp4
ffprobe -v error -show_streams -of json ../River.mp4 > streams.json
python3 - <<'PY'
import json
from pathlib import Path

tracks = json.loads(Path("streams.json").read_text())["streams"]
video, audio = tracks
assert video["codec_name"] == "h264" and audio["codec_name"] == "aac"
assert (video["width"], video["height"], video["nb_frames"]) == (448, 252, "90")
assert all(abs(float(t["duration"]) - 6) < .025 for t in tracks)
print("River.mp4", Path("../River.mp4").stat().st_size, "bytes")
PY
ffmpeg -v error -nostdin -xerror -i ../River.mp4 -f null -
