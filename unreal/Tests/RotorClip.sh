#!/usr/bin/env bash
# Из unreal/. Непрерывные 15–37 секунд прогона №1. Поля с текстом вне игрового кадра.
set -euo pipefail
d=${1:?scene}
out=${2:?Rotor.mp4}
test "$(wc -c < "$d/rotor.s16")" -eq 7104000
python3 -B - "$d" <<'PY' | ffmpeg -v error -y -f rawvideo -video_size 480x274 -pixel_format rgb24 -framerate 10 -i pipe:0 \
    -f s16le -ar 48000 -ac 2 -ss 15 -t 22.0 -i "$d/rotor.s16" \
    -c:v libx264 -threads 3 -crf 28 -pix_fmt yuv420p -af volume=14dB -c:a aac -b:a 56k -movflags +faststart "$out"
import csv
import sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

d = Path(sys.argv[1])
with (d/'plan1.csv').open(encoding='utf-8-sig', newline='') as f:
    plan = list(csv.DictReader(f))
small = ImageFont.truetype('DejaVuSans.ttf', 12)
title = ImageFont.truetype('DejaVuSans.ttf', 16)
gold, mint, paper = '#efbd76', '#88f4da', '#f5f4eb'
for i in range(220):
    tick = 1800 + i*12
    row = plan[tick]
    assert int(row['tick']) == tick and int(row['pick']) == 0
    img = Image.new('RGB', (480, 274), '#0b1720')
    shot = Image.open(d/f't{tick/120:.2f}.jpg')
    assert shot.size == (480, 200)
    gray = shot.convert('L')
    assert gray.resize((1, 1)).getpixel((0, 0)) > 10, tick
    img.paste(shot, (0, 24))
    draw = ImageDraw.Draw(img)
    draw.text((10, 4), '№88   /   Blender Cycles   /   Шумы C++ без озвучки   /   Вне UE', paper, font=small)
    if 3600 <= tick < 4080:
        assert not row['line']
        locked = int(row["locked"])
        offset, speed = float(row["drift"]), float(row["speed"])
        text = ("E    Выйти на связь с Ромой" if locked else
                "1    Держи левее" if offset > .85 else "Отпусти и удержи створ")
        def at(m):
            return round(240 + 37*m)
        draw.rectangle((48, 259, 432, 261), '#8b9fad')
        draw.rectangle((at(-.85),255,at(.85),264),mint if locked else gold)
        x, y = at(offset), at(offset + speed/4.)
        draw.rectangle((y-2,251,y+2,254),mint)
        draw.rectangle((x-1,253,x+1,266),paper)
        draw.text((240,237),text,mint if locked else paper,font=title,anchor='mm')
    else:
        assert row['speaker'] and row['line']
        text = row['speaker']+'    '+row['line']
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
assert int(tracks[0]["nb_frames"]) == 220 and all(abs(float(t["duration"])-22.0)<.002 for t in tracks)
print("220 frames with stereo Foley", Path(sys.argv[1]).stat().st_size, "bytes")
PY
