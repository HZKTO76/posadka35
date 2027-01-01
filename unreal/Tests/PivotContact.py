"""Сравнение одной точки левой подошвы. python Tests/PivotContact.py old.csv new.csv out.png"""
import argparse
import csv
from math import ceil, isfinite
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont


HZ = 30
WINDOW = range(1, 13)
FOCUS = range(2, 8)


def read(path):
    with path.open(encoding="utf-8", newline="") as stream:
        rows = {}
        point = {}
        for row in csv.DictReader(stream):
            key = int(row["tick"]), int(row["side"])
            index = int(row["sole_index"])
            if index < 0 or point.setdefault(key[1], index) != index:
                raise ValueError(f"Смена точки подошвы в кадре {key}")
            speed = float(row["speed_cm_s"])
            if (key in rows or int(row["hz"]) != HZ or float(row["angle"]) != -45
                    or not isfinite(speed) or speed < 0 or row["loaded"] not in ("0", "1")):
                raise ValueError(f"Некорректный отсчёт {key} в {path}")
            rows[key] = speed if row["loaded"] == "1" else None
    if rows.keys() != {(tick, side) for tick in range(HZ + 1) for side in (0, 1)}:
        raise ValueError(f"Нужны кадры 0–30 обеих ног в {path}")
    return point[0], {tick: rows[tick, 0] for tick in WINDOW}


def plot(old, new, output):
    runs = (old, new)
    common = [i for i in FOCUS if all(run[i] is not None for run in runs)]
    if not common:
        raise ValueError("Нет общих интервалов контакта на кадрах 2–7")
    image = Image.new("RGB", (1120, 612), "#10202e")
    draw = ImageDraw.Draw(image)
    white, dim, grid = "#f0f5f8", "#b1c4cf", "#344957"
    colors = ("#ffbd78", "#5bdfc4")

    def text(x, y, label, size, color=white, bold=False, anchor="lm"):
        font = ImageFont.truetype("DejaVuSans-Bold.ttf" if bold else "DejaVuSans.ttf", size)
        draw.text((x, y), str(label), fill=color, font=font, anchor=anchor)

    text(40, 40, "УТЮГ    /    ПОВОРОТ −45°    /    30 Гц", 16, colors[1], True)
    text(1080, 40, "Стенд C++ вне UE", 17, dim, anchor="rm")
    text(38, 87, "Скольжение левой стопы", 36, bold=True)
    text(1080, 89, "Первые 0,4 с после команды", 19, dim, anchor="rm")
    draw.line((40, 130, 1080, 130), grid)

    text(40, 167, "Скорость точки подошвы, см/с", 20, bold=True)
    for j, name in enumerate(("До", "После")):
        x = 570 + 90*j
        draw.rectangle((x, 160, x+15, 175), colors[j])
        text(x+24, 167, name, 17)

    # Каждая пара столбцов относится к интервалу между кадрами i−1 и i.
    left, bottom, width, height = 86, 455, 58, 240
    peak = max(value for run in runs for value in run.values() if value is not None)
    step = 10*max(1, ceil(peak / 40))
    draw.rectangle((left+width, 197, left+7*width, 483), "#1c3343")
    for line in range(5):
        y = bottom - line*height//4
        draw.line((left, y, left+12*width, y), grid if line else dim)
        text(left-13, y, line*step, 15, dim, anchor="rm")
    for i in WINDOW:
        cx = left + i*width - width//2
        text(cx, 474, i, 16, white if i in FOCUS else dim, i in FOCUS, "mm")
        text(cx, 500, round(i*1000/HZ), 14, dim, anchor="mm")
        for j, run in enumerate(runs):
            x = cx - 10 + 20*j
            if run[i] is None:
                text(x, bottom-10, "—", 15, colors[j], anchor="mm")
            else:
                length = round(run[i] * height / (4*step))
                if length:
                    draw.rectangle((x-8, bottom-length, x+8, bottom-1), colors[j])
    text(73, 474, "Кадр", 14, dim, anchor="rm")
    text(73, 500, "мс", 14, dim, anchor="rm")

    draw.line((808, 159, 808, 507), grid)
    text(835, 167, "Кадры 2–7", 21, bold=True)
    text(835, 202, "Контакт в обоих прогонах", 16, dim)
    text(835, 227, f"на {len(common)} из {len(FOCUS)} интервалов", 16, dim)
    for x, name, color in zip((885, 1020), ("До", "После"), colors):
        text(x, 278, name, 17, color, True, "mm")
    for y, name, metric in ((320, "Путь по полу, мм", lambda speeds: sum(speeds)*10/HZ),
                            (422, "Пик скорости, см/с", max)):
        draw.line((835, y-20, 1080, y-20), grid)
        text(835, y, name, 16, dim)
        for j, run in enumerate(runs):
            value = metric([run[i] for i in common])
            text(885 + 135*j, y+43, round(value), 35, colors[j], True, "mm")

    draw.line((40, 533, 1080, 533), grid)
    text(40, 558, "Контакт засчитан, если одна и та же точка подошвы в двух соседних кадрах не выше 8 мм над полом.", 16, dim)
    text(40, 584, "Прочерк означает отсутствие контакта. Кадр указывает конец интервала.", 16, dim)
    image.quantize(192).save(output, format="PNG", optimize=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("old", "new", "output"):
        parser.add_argument(arg, type=Path)
    args = parser.parse_args()
    first, before = read(args.old)
    second, after = read(args.new)
    if first != second:
        parser.error("В двух прогонах выбраны разные вершины левой подошвы")
    plot(before, after, args.output)
