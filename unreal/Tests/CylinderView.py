"""№61. Схема из двух CSV и игровой ломаной, без рендера.
python3 -B Tests/CylinderView.py Saved/Cylinder Saved/Cylinder
Pillow, DejaVu Sans. Дороги © участники OpenStreetMap, ODbL 1.0.
"""
import argparse
import csv
import math
import re
from functools import lru_cache
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

INK, PANEL, GRID = "#0d141e", "#111e2a", "#1d303e"
PALE, MUTED, TEXT = "#cad8e2", "#91aaba", "#f4f6f2"
MINT, AMBER, RAIN = "#62e4cd", "#ffc65e", "#76baff"
SCALE = 2


def csv_rows(path):
    with path.open(encoding="utf-8-sig", newline="") as src:
        return list(csv.DictReader(src))


def num(x, n=1):
    return f"{x:,.{n}f}".replace(",", " ").replace(".", ",")


def route(source):
    rows = sorted(csv_rows(source/"cylinder-road.csv"), key=lambda r: int(r["hz"]))
    assert [int(r["hz"]) for r in rows] == [30, 60, 120]
    for field in ("metres", "guide_m", "seconds", "max_kph"):
        assert len({row[field] for row in rows}) == 1
    times = []
    for i in range(1, 4):
        seconds = [int(r[f"qte{i}_frames"])/int(r["hz"]) for r in rows]
        assert min(seconds) > 0. and max(seconds)-min(seconds) < .05
        times.append(seconds[-1])
    road = Path(__file__).resolve().parents[1]/"Source/Posadka35/PosadkaCylinderRoad.h"
    body = road.read_text(encoding="utf-8").split("Loop[]={")[1].split("};")[0]
    loop = [(float(x), float(y)) for x, y in re.findall(r"\{(-?[\d.]+),(-?[\d.]+)\}", body)]
    total = sum(map(math.dist, loop, loop[1:]))
    assert loop[0] == loop[-1] and abs(float(rows[0]["guide_m"])-total) < 1.e-5
    return loop, total, times, rows[-1]


def braking(source):
    data = csv_rows(source/"cylinder-drive.csv")
    expected = {(hz, run) for hz in (30, 60, 120) for run in (1, 2)}
    result = []
    for model, label in [("torp", "ВАЗ-2114"), ("vaz2103", "ВАЗ-2103")]:
        sample = []
        for surface in ("dry", "wet"):
            group = [r for r in data if r["model"] == model and r["road"] == surface]
            assert len(group) == len(expected)
            assert {(int(r["hz"]), int(r["run"])) for r in group} == expected
            d = [float(r["42_0_m"]) for r in group]
            assert 0. < min(d) <= max(d) < 10. and max(d)-min(d) < .001
            sample.append(sum(d)/len(d))
        assert sample[1] > sample[0]
        result.append((label, *sample))
    return result


@lru_cache(None)
def font(size, bold):
    return ImageFont.truetype("DejaVuSans" + ("-Bold" if bold else "") + ".ttf", size*SCALE)


def draw(source, dest):
    loop, length, times, row = route(source)
    image = Image.new("RGB", (1440*SCALE, 940*SCALE), INK)
    d = ImageDraw.Draw(image)

    def pt(x, y):
        return round(x*SCALE), round(y*SCALE)

    def text(x, y, s, size, color=TEXT, bold=False, anchor="lm"):
        f = font(size, bold)
        box = d.textbbox(pt(x, y), s, font=f, anchor=anchor)
        assert 0 <= box[0] < box[2] <= image.width and 0 <= box[1] < box[3] <= image.height, s
        d.text(pt(x, y), s, fill=color, font=f, anchor=anchor)

    def line(points, color, width=1):
        d.line([pt(*p) for p in points], fill=color, width=width*SCALE, joint="curve")

    def rect(a, b, color, radius=0):
        d.rounded_rectangle((pt(*a), pt(*b)), radius=radius*SCALE, fill=color)

    def circle(x, y, r, color):
        d.ellipse((pt(x-r, y-r), pt(x+r, y+r)), fill=color)

    # Вид сверху. В UE ось +X направлена на юг, +Y на запад.
    def plot(x, y):
        return 135.-2.28*y, 36.+2.28*x

    def along(s):
        for a, b in zip(loop, loop[1:]):
            m = math.dist(a, b)
            if s <= m:
                return plot(*(p+(q-p)*s/m for p, q in zip(a, b)))
            s -= m
        return plot(*loop[-1])

    def arrow(s):
        x, y = along(s)
        u, v = along(s+1.)
        a, b = (u-x)/2.28, (v-y)/2.28
        for wide, color in [(10, PANEL), (5, MINT)]:
            line([(x-7*a-q*10*b, y-7*b+q*10*a) if q else (x+5*a, y+5*b) for q in (-1, 0, 1)], color, wide)

    text(51, 36, "ПОСАДКА 35     /     ХАРОВСК", 17, MINT, True)
    text(48, 86, "Восемь цилиндров", 46, TEXT, True)
    text(1391, 42, "МИССИЯ   61", 22, AMBER, True, "rm")
    text(1391, 89, "Проверка вне Unreal Engine    /    30, 60 и 120 Гц", 19, PALE, False, "rm")
    rect((44, 144), (886, 813), PANEL, 20)
    for x in range(135, 861, 114):
        line([(x, 159), (x, 797)], GRID)
    for y in range(264, 800, 114):
        line([(57, y), (873, y)], GRID)
    points = [plot(*p) for p in loop]
    for width, color in [(22, INK), (14, "#2d5361"), (5, MINT)]:
        line(points, color, width)
    for s in (80, 328, 592, 812):
        arrow(s)
    text(808, 176, "С", 17, PALE, True, "mm")
    line([(808, 196), (808, 222)], MUTED, 2)
    d.polygon([pt(808, 189), pt(800, 211), pt(808, 206), pt(816, 211)], fill=PALE)
    # Шахматная линия в месте общей касательной первого и последнего звена.
    x, y = points[0]
    line([(x, y-16), (x, 222)], PALE, 2)
    for i in range(3):
        for j in range(6):
            px, py = x-10.5+i*7, y-21+j*7
            rect((px, py), (px+7, py+7), PALE if (i+j) % 2 else INK)
    text(x, 180, "Гостиница «Север»", 23, TEXT, True, "mm")
    text(x, 208, "Старт и финиш на Советской", 17, PALE, False, "mm")
    text(464, 398, "КРУГ НА ВАЗ-2114", 18, MINT, True, "mm")
    text(464, 465, f'{num(float(row["metres"]))} м', 60, TEXT, True, "mm")
    t = float(row["seconds"])
    text(464, 527, f'{int(t//60)} мин {num(t%60)} с    /    до {num(float(row["max_kph"]), 0)} км/ч',
         21, PALE, False, "mm")
    for i, (time, dx, dy) in enumerate(zip(times, [45, 0, -45], [0, -80, 0]), 1):
        s = i*length/4
        x, y = along(s)
        anchor = ("lm", "mm", "rm")[i-1]
        circle(x, y, 28, INK)
        circle(x, y, 23, AMBER)
        text(x, y, str(i), 26, INK, True, "mm")
        text(x+dx, y+dy-14, f"{num(s, 0)} м", 24, TEXT, True, anchor)
        text(x+dx, y+dy+16, f"{num(time)} с на кадр", 18, AMBER, False, anchor)
    line([(659, 783), (659, 792), (773, 792), (773, 783)], PALE, 2)
    text(716, 777, "50 м", 15, PALE, False, "mm")

    text(930, 181, "Тормозной путь", 33, TEXT, True)
    text(931, 228, "От 42 км/ч до остановки", 22, PALE)
    text(931, 264, "Тормоз нажат при 50 км/ч", 18, MUTED)
    for i, (label, dry, wet) in enumerate(braking(source)):
        y = 336+230*i
        line([(931, y-39), (1390, y-39)], GRID, 2)
        text(931, y, label, 25, TEXT, True)
        text(1390, y, f"+{num(wet-dry, 2)} м в дождь", 19, RAIN, True, "rm")
        for j, (mode, m, color) in enumerate([("Сухо", dry, PALE), ("Дождь", wet, RAIN)]):
            yy = y+60+50*j
            text(932, yy, mode, 18, PALE)
            rect((1014, yy-7), (1284, yy+7), GRID, 3)
            rect((1014, yy-7), (1014+27*m, yy+7), color, 3)
            text(1390, yy, f"{num(m, 2)} м", 20, color, True, "rm")
    line([(931, 714), (1390, 714)], GRID, 2)
    text(931, 740, "Отдельный расчёт C++ на прямой.", 18, PALE)
    text(931, 768, "Время реакции водителя не учитывается.", 18, MUTED)
    text(931, 796, "Прирост рассчитан до округления.", 18, MUTED)
    text(49, 849, "Кинематический прогон по P35M. Время на снимок учитывает скорость и положение машины в каждом секторе.", 19, PALE)
    text(49, 892, "Данные   /   PosadkaCylinderRoad.h    •    cylinder-road.csv    •    cylinder-drive.csv", 16, MUTED)
    text(1391, 892, "© участники OpenStreetMap    /    ODbL 1.0", 16, MUTED, False, "rm")
    image = image.resize((1440, 940), Image.Resampling.LANCZOS)
    dest.mkdir(parents=True, exist_ok=True)
    file = dest/"Cylinder.jpg"
    image.save(file, quality=85, optimize=True, subsampling=0)
    assert file.stat().st_size < 200_000


if __name__ == "__main__":
    cli = argparse.ArgumentParser()
    cli.add_argument("data", type=Path)
    cli.add_argument("out", type=Path)
    args = cli.parse_args()
    draw(args.data, args.out)
