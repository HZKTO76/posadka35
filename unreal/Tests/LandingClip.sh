#!/usr/bin/env bash
# Из unreal/. Непрерывные 27–58,5 с прогона №35. Поля с текстом вне игрового кадра.
set -euo pipefail
d=${1:?scene}
out=${2:?Landing.mp4}
test "$(wc -c < "$d/landing.s16")" -eq 13824000
python3 -B - "$d" <<'PY' | ffmpeg -v error -y -f rawvideo -video_size 480x274 -pixel_format rgb24 -framerate 10 -i pipe:0 \
    -f s16le -ar 48000 -ac 2 -ss 27 -t 31.5 -i "$d/landing.s16" \
    -c:v libx264 -threads 3 -crf 28 -pix_fmt yuv420p -af volume=8dB -c:a aac -b:a 56k -movflags +faststart "$out"
import csv
import sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

d = Path(sys.argv[1])
with (d/'plan35.csv').open(encoding='utf-8-sig', newline='') as f:
    plan = list(csv.DictReader(f))
small = ImageFont.truetype('DejaVuSans.ttf', 12)
title = ImageFont.truetype('DejaVuSans.ttf', 15)
gold, mint, paper = '#efbd76', '#88f4da', '#f5f4eb'
for i in range(315):
    tick = 3240 + i*12
    row = plan[tick]
    assert int(row['tick']) == tick and int(row['pick']) == (3 if tick >= 5040 else 0)
    img = Image.new('RGB', (480, 274), '#0b1720')
    shot = Image.open(d/f't{tick/120:.2f}.jpg')
    assert shot.size == (480, 200)
    gray = shot.convert('L')
    assert gray.resize((1, 1)).getpixel((0, 0)) > 10, tick
    img.paste(shot, (0, 24))
    draw = ImageDraw.Draw(img)
    draw.text((10, 4), '№89   /   Blender Cycles   /   Шумы C++ без озвучки   /   Вне UE', paper, font=small)
    phase = int(row['phase'])
    if phase == 4:
        assert int(row['utug']) and not row['line']
        draw.text((240,248),'Tab    Переключиться на Царёва',mint,font=title,anchor='mm')
    elif phase == 6:
        assert not int(row['utug']) and not row['line']
        draw.text((240,239),'1   Шкипер      2   Рокко      3   Оба',paper,font=title,anchor='mm')
        draw.text((240,259),'Утюг помнит, на какой свист откликается Рокко',mint,font=small,anchor='mm')
    elif phase == 7:
        assert not row['line']
        ready = int(row['window'])
        draw.rectangle((48,258,432,261),'#8b9fad')
        def at(t):
            return round(48 + 128*t)
        draw.rectangle((at(1.18),254,at(1.82),265),mint if ready else gold)
        x = at(float(row['cycle']))
        draw.rectangle((x-1,250,x+1,268),paper)
        draw.text((240,237),'E    Бросить круг!' if ready else 'Дождись волны',mint if ready else paper,font=title,anchor='mm')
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
assert int(tracks[0]["nb_frames"]) == 315 and all(abs(float(t["duration"])-31.5)<.002 for t in tracks)
print("315 frames with stereo Foley", Path(sys.argv[1]).stat().st_size, "bytes")
PY
