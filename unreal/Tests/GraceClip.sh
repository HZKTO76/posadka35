#!/usr/bin/env bash
# Из unreal/. Непрерывные 33,0–56,4 секунды прогона №7. Поля с текстом вне игрового кадра.
set -euo pipefail
d=${1:?scene}
out=${2:?Grace.mp4}
test "$(wc -c < "$d/grace.s16")" -eq 11404800
python3 -B - "$d" <<'PY' | ffmpeg -v error -y -f rawvideo -video_size 480x274 -pixel_format rgb24 -framerate 10 -i pipe:0 \
    -f s16le -ar 48000 -ac 2 -ss 33 -t 23.4 -i "$d/grace.s16" \
    -c:v libx264 -threads 3 -crf 28 -pix_fmt yuv420p -af volume=10dB -c:a aac -b:a 56k -movflags +faststart "$out"
import csv
import sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

d = Path(sys.argv[1])
with (d/'plan7.csv').open(encoding='utf-8-sig', newline='') as f:
    plan = list(csv.DictReader(f))
small = ImageFont.truetype('DejaVuSans.ttf', 12)
title = ImageFont.truetype('DejaVuSans.ttf', 16)
gold, mint, paper = '#efbd76', '#88f4da', '#f5f4eb'
for i in range(234):
    tick = 3960 + i*12
    row = plan[tick]
    assert int(row['tick']) == tick and int(row['pick']) == 1
    img = Image.new('RGB', (480, 274), '#0b1720')
    shot = Image.open(d/f't{tick/120:.2f}.jpg')
    assert shot.size == (480, 200)
    gray = shot.convert('L')
    assert gray.resize((1, 1)).getpixel((0, 0)) > 16, tick
    if row['cut'] == '823':
        # Рукав не должен закрывать кнопку, метку или стрелку.
        assert sum(gray.histogram()[:18]) < 480*200*.15, tick
    img.paste(shot, (0, 24))
    draw = ImageDraw.Draw(img)
    draw.text((10, 4), '№85   /   Blender Cycles   /   Шумы C++ без озвучки   /   Вне UE', paper, font=small)
    if 3960 <= tick < 4608:
        hit = int(row['matched'])
        assert not row['line'] and hit == (tick > 4416)
        assert int(row['stopped']) == hit and int(row['moving']) == 1-hit
        text = ('Есть. Слушай, Утюг' if hit else
                'E    Стоп! Метка у стрелки' if int(row['window']) else 'Останови катушку на жёлтой метке')
        def at(sec):
            return round(29 + 422*sec/5.4)
        draw.rectangle((29, 259, 451, 261), '#8b9fad')
        draw.rectangle((at(3.55), 257, at(4.05), 263), mint if hit or int(row['window']) else gold)
        p = at(float(row['hit'] if hit else row['elapsed']))
        draw.rectangle((p-1, 254, p+1, 266), paper)
        draw.text((240, 239), text, mint if hit else paper, font=title, anchor='mm')
    else:
        assert row['speaker'] and row['line']
        tape = row['cut']=='824' and int(row['matched'])
        if tape:
            assert row['speaker']=='ГОША'
        text = row['speaker']+(' · ПЛЁНКА' if tape else '')+'    '+row['line']
        assert draw.textlength(text, font=title) <= 470
        draw.text((240, 248), text, paper, font=title, anchor='mm')
    sys.stdout.buffer.write(img.tobytes())
PY
ffmpeg -v error -xerror -i "$out" -f null -
python3 -B - "$out" <<'PY'
import json, subprocess, sys
from pathlib import Path
tracks = json.loads(subprocess.check_output(["ffprobe","-v","error","-show_streams","-of","json",sys.argv[1]]))["streams"]
assert [t["codec_name"] for t in tracks] == ["h264", "aac"]
assert int(tracks[0]["nb_frames"]) == 234 and all(abs(float(t["duration"])-23.4)<.002 for t in tracks)
print("234 frames with stereo Foley", Path(sys.argv[1]).stat().st_size, "bytes")
PY
