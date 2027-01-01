#!/usr/bin/env bash
# Из unreal/. Непрерывные 33,0–53,4 секунды прогона №5. Поля с текстом вне игрового кадра.
set -euo pipefail
d=${1:?scene}
out=${2:?Price.mp4}
test "$(wc -c < "$d/price.s16")" -eq 11404800
python3 -B - "$d" <<'PY' | ffmpeg -v error -y -f rawvideo -video_size 480x274 -pixel_format rgb24 -framerate 10 -i pipe:0 \
    -f s16le -ar 48000 -ac 2 -ss 33 -t 20.4 -i "$d/price.s16" \
    -c:v libx264 -threads 3 -crf 27 -pix_fmt yuv420p -af volume=10dB -c:a aac -b:a 56k -movflags +faststart "$out"
import csv
import sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

d = Path(sys.argv[1])
with (d/'plan5.csv').open(encoding='utf-8-sig', newline='') as f:
    plan = list(csv.DictReader(f))
small = ImageFont.truetype('DejaVuSans.ttf', 12)
title = ImageFont.truetype('DejaVuSans.ttf', 16)
gold, mint, paper = '#efbd76', '#88f4da', '#f5f4eb'
for i in range(204):
    tick = 3960 + i*12
    row = plan[tick]
    assert int(row['tick']) == tick and int(row['pick']) == 1
    img = Image.new('RGB', (480, 274), '#0b1720')
    shot = Image.open(d/f't{tick/120:.2f}.jpg')
    assert shot.size == (480, 200)
    gray = shot.convert('L')
    assert gray.resize((1, 1)).getpixel((0, 0)) > 30, tick
    if row['cut'] == '803':
        # Рукав не должен закрывать кнопку, надпись или обе лампы.
        assert sum(gray.histogram()[:18]) < 480*200*.15, tick
    img.paste(shot, (0, 24))
    draw = ImageDraw.Draw(img)
    draw.text((10, 4), '№84   /   Blender Cycles   /   Шумы C++ без озвучки   /   Вне UE', paper, font=small)
    if 3960 <= tick < 4608:
        hit = int(row['matched'])
        assert not row['line'] and hit == (tick > 4392)
        text = ('Причал на связи' if int(row['live']) else 'Царёв нажал клавишу' if hit else
                'E    Открыть линию' if int(row['window']) else 'Ответь на второй звонок')
        def at(sec):
            return round(29 + 422*sec/5.4)
        draw.rectangle((29, 259, 451, 261), '#8b9fad')
        draw.rectangle((at(3.25), 257, at(4.10), 263), mint if hit or int(row['window']) else gold)
        for p in [at(1.05), at(3.45)]:
            draw.rectangle((p-1, 255, p+1, 265), gold)
        for p in [at(float(row['elapsed']))]:
            draw.rectangle((p-1, 254, p+1, 266), paper)
        draw.text((240, 239), text, mint if hit else paper, font=title, anchor='mm')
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
assert int(tracks[0]["nb_frames"]) == 204 and all(abs(float(t["duration"])-20.4)<.002 for t in tracks)
print("204 frames with stereo Foley", Path(sys.argv[1]).stat().st_size, "bytes")
PY
