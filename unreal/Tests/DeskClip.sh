#!/usr/bin/env bash
# Из unreal/. Непрерывные 18–57 с прогона №24. Поля с текстом вне игрового кадра.
set -euo pipefail
d=${1:?scene}
out=${2:?Desk.mp4}
test "$(wc -c < "$d/desk.s16")" -eq 10944000
python3 -B - "$d" <<'PY' | ffmpeg -v error -y -f rawvideo -video_size 480x274 -pixel_format rgb24 -framerate 8 -i pipe:0 \
    -f s16le -ar 48000 -ac 2 -ss 18 -t 39.0 -i "$d/desk.s16" \
    -c:v libx264 -threads 3 -crf 28 -pix_fmt yuv420p -af volume=7dB -c:a aac -b:a 56k -movflags +faststart "$out"
import csv
import sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

d = Path(sys.argv[1])
with (d/'plan24.csv').open(encoding='utf-8-sig', newline='') as f:
    plan = list(csv.DictReader(f))
small = ImageFont.truetype('DejaVuSans.ttf', 12)
title = ImageFont.truetype('DejaVuSans.ttf', 15)
gold, mint, paper = '#efbd76', '#88f4da', '#f5f4eb'
for i in range(312):
    tick = 2160 + i*15
    row = plan[tick]
    assert int(row['tick']) == tick and int(row['pick']) == (3 if tick>=3600 else 0)
    img = Image.new('RGB', (480, 274), '#0b1720')
    shot = Image.open(d/f't{tick/120:.2f}.jpg')
    assert shot.size == (480, 200)
    gray = shot.convert('L')
    assert gray.resize((1, 1)).getpixel((0, 0)) > 10, tick
    img.paste(shot, (0, 24))
    draw = ImageDraw.Draw(img)
    draw.text((10, 4), '№91   /   Blender Cycles   /   Шумы C++ без озвучки   /   Вне UE', paper, font=small)
    phase = int(row['phase'])
    if phase == 2:
        assert int(row['copy']) and not row['line']
        draw.text((240,238),'Enter   Прослушать звонок',paper,font=title,anchor='mm')
        draw.text((240,258),'3   Попросить внести запись в протокол',mint,font=small,anchor='mm')
    elif phase == 5:
        assert not row['line']
        held = float(row['turn'])
        draw.text((240,237),'Удерживай E, чтобы развернуть лист',paper,font=title,anchor='mm')
        draw.rectangle((48,255,432,260),'#607480')
        if held:
            draw.rectangle((48,255,round(48+384*held),260),mint)
    elif phase == 7:
        assert not row['line']
        draw.text((240,239),'Звонок в протоколе. Защита только Утюгу.',paper,font=title,anchor='mm')
        draw.text((240,259),'Tab   Изменить ответ         E   К конвою',mint,font=small,anchor='mm')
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
assert int(tracks[0]["nb_frames"]) == 312 and all(abs(float(t["duration"])-39.0)<.002 for t in tracks)
print("312 frames with stereo Foley", Path(sys.argv[1]).stat().st_size, "bytes")
PY
