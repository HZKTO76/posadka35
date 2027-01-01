"""Render DrawChapters commands from the live C++ input trace using an external font."""
import sys
from functools import lru_cache
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

root = Path(sys.argv[1])
assert (root / "bend.s16").stat().st_size == 16*48000*4


@lru_cache(None)
def font(height):
    return ImageFont.truetype("DejaVuSans.ttf", height)


def emit(img):
    sys.stdout.buffer.write(img.resize((848, 516), Image.Resampling.LANCZOS).tobytes())


img = None
frames = 0
for command in (root / "bend-draw.txt").read_text(encoding="utf8").splitlines():
    data = command.split(" ", 8)
    if data[0] == "F":
        if img is not None:
            emit(img)
        assert int(data[1]) == frames*4
        frames += 1
        img = Image.new("RGB", (1060, 645), "#0b131d")
        draw = ImageDraw.Draw(img)
        draw.text((35, 22), "№92    /    Команды HUD и звук C++    /    Шрифт DejaVu    /    Вне UE",
                  "#92c4d1", font=font(18), anchor="lm")
        if int(data[2]):
            draw.text((1024, 22), "Нажатие    " + ("E" if data[2] == "1" else "Tab"),
                      "#ffc66b", font=font(20), anchor="rm")
        continue
    x, y, w, h = map(float, data[1:5])
    color = tuple(map(int, data[5:8]))
    if data[0] == "B":
        if w > 0:
            draw.rectangle((x, y+45, x+w, y+h+45), color)
    else:
        assert data[0] == "L" and data[8]
        height = round(h)
        while draw.textlength(data[8], font=font(height)) > w:
            height -= 1
        assert height >= 14
        draw.text((x, y+45+h/2), data[8], color, font=font(height), anchor="lm")
assert frames == 240
emit(img)
