"""Визуализация звонка по TickChapters (60 Гц), HUD и PCM проекта. Вне UE."""
from array import array
from collections import defaultdict
from csv import DictReader
from functools import lru_cache
from pathlib import Path
from subprocess import Popen, PIPE
import sys
from PIL import Image, ImageDraw, ImageFont

root = Path(sys.argv[1])
with (root / "familiar-call.csv").open(encoding="utf-8") as src:
    frames = list(DictReader(src))

commands = defaultdict(list)
for row in (root / "commands.csv").read_text(encoding="utf-8").splitlines():
    i, op, x, y, width, height, rgb, size, text = row.split(",", 8)
    commands[int(i)].append((op, float(x), float(y), float(width), float(height),
                             "#" + rgb, int(float(size)), text))
assert len(commands) == 180 and len(frames) == 960
pcm = array("h", (root / "familiar.s16").read_bytes())
assert len(pcm) == 16 * 96000 and sys.byteorder == "little"
# 360 столбцов по всем сэмплам, шкала пиков с корнем для тихого эфира.
bars = []
for j in range(360):
    signal = pcm[j * len(pcm) // 360:(j+1) * len(pcm) // 360]
    bars.append(round((max(map(abs, signal)) / 32768)**.5 * 37))
presses = [(i, frame["key"]) for i, frame in enumerate(frames) if frame["key"] != "-"]
teal, dim, gold, white = "#76e5ca", "#9aacbc", "#ffc672", "#fffaf1"
slate = "#304559"


@lru_cache(None)
def face(size, bold):
    return ImageFont.truetype("DejaVuSans" + ("-Bold" if bold else "") + ".ttf", size * 2)


def shot(i):
    im = Image.new("RGB", (1600, 900), "#070f19")
    draw = ImageDraw.Draw(im)

    def rect(x, y, w, h, color):
        draw.rectangle((round(x*2), round(y*2), round((x+w)*2)-1, round((y+h)*2)-1), fill=color)

    def label(x, y, txt, sz=16, color=white, bold=False, width=740):
        while face(sz, bold).getlength(txt) > width*2 and sz > 10:
            sz -= 1
        draw.text((2*x, 2*y), txt, font=face(sz, bold), fill=color, anchor="lm")

    t = i * 5
    row = frames[t]
    label(30, 31, "ПОСАДКА 35     /     ГЛАВА 2", 15, teal, True)
    label(530, 31, "СТЕНД C++     /     ВНЕ UE", 15, dim, True)
    rect(30, 55, 740, 1, slate)
    if i < 180:
        for op, x, y, w, h, color, size, words in commands[i]:
            if op == "box":
                if w > 0 and h > 0:
                    rect(x+4, y+79, w, h, color)
            else:
                label(x+4, y+79, words, size, color, False, w)
    else:
        label(32, 140, "33    /    ВЫЕЗД ДО ПОЛУДНЯ", 18, teal, True)
        label(32, 184, "Доступен автобус БПАН", 27, white, True)
        label(32, 228, "Решение записано в журнал", 17, dim)

    label(530, 94, "ЗА РУЛЁМ", 14, dim, True)
    driver = "Царёв" if row["driver"] == "1" else "Утюг"
    label(528, 132, driver, 30, white, True)
    rect(530, 166, 240, 1, slate)
    label(530, 195, "ОТВЕТ ДРУЗЕЙ", 14, dim, True)
    progress = 2 if row["relay"] == "1" or i >= 180 else int(row["state"] in ("3", "4"))
    for k, name in enumerate(("Царёв", "Утюг")):
        color = teal if progress > k else slate
        rect(530, 221+36*k, 5, 22, color)
        label(548, 232+36*k, name, 17, white if progress > k else dim)
        label(659, 232+36*k, "попал" if progress > k else "ждёт", 16, teal if progress > k else dim)

    for at, key in presses:
        x = 38 + at*.75
        highlight = at <= t < at + 30
        if highlight:
            rect(x-12, 315, 38, 24, gold)
        label(x-7, 327, key, 15, "#071522" if highlight else (gold if at <= t else dim), True)
    for j, half in enumerate(bars):
        rect(38+2*j, 373-half, 1.5, 2*half+1, teal if j*960 <= 360*t else slate)
    rect(38+t*.75, 345, 2, 56, gold)
    label(30, 424, "Звук проекта   /   Сигналы и запись Царёва   /   Реплики в титрах", 15, dim)
    label(674, 424, f"{t/60:04.1f} / 16 с", 15, white)
    return im.resize((800, 450), Image.Resampling.LANCZOS)


cmd = ["ffmpeg", "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24",
       "-s", "800x450", "-r", "12", "-i", "-", "-f", "s16le", "-ac", "2", "-ar", "48000",
       "-i", str(root / "familiar.s16"), "-c:v", "libx264", "-threads", "2", "-crf", "22",
       "-pix_fmt", "yuv420p", "-c:a", "aac", "-b:a", "64k", "-movflags", "+faststart",
       str(root / "Familiar.mp4")]
with Popen(cmd, stdin=PIPE) as encoder:
    for index in range(192):
        picture = shot(index)
        if index == 126:
            picture.save(root / "Familiar.jpg", quality=92, subsampling=0)
        encoder.stdin.write(picture.tobytes())
    encoder.stdin.close()
    assert encoder.wait() == 0
