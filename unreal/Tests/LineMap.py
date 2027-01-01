"""№81. Схема из track1..3.csv и line-road.csv после Tests/LineRoad.py.
  python3 -B Tests/LineMap.py Content/PosadkaData Saved/Line
Нужны NumPy, Pillow и DejaVu Sans. Данные © участники OpenStreetMap, ODbL 1.0.
"""
import argparse
import csv
from functools import lru_cache
import json
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont


INK, LAND, FRAME = "#101921", "#162430", "#344451"
WHITE, LIGHT, DIM = "#f2f5f4", "#c4d4da", "#90a8b6"
PAINT = ("#64f2ca", "#ffca69", "#f48ea5")
W, H, AA = 1512, 976, 3


@lru_cache(None)
def font(size, bold):
    return ImageFont.truetype("DejaVuSans"+("-Bold" if bold else "")+".ttf", size*AA)


def pt(x, y):
    return round(x*AA), round(y*AA)


def draw(data, folder):
    with (folder/"line-road.csv").open(encoding="utf-8", newline="") as source:
        rows = [row for row in csv.DictReader(source) if row["hz"] == "120"]
    assert [int(r["pick"]) for r in rows] == [1, 2, 3]
    tracks = []
    for i, row in enumerate(rows, 1):
        t, x, y, speed, yaw = np.loadtxt(folder/f"track{i}.csv", skiprows=1, delimiter=",").T
        assert len(t) == int(row["poses"])
        assert abs(np.hypot(np.diff(x), np.diff(y)).sum()-float(row["metres"])) < .1
        # X UE растёт на юг, Y на запад. Масштаб один пиксель на метр до сжатия.
        tracks.append(np.stack([-y-510., x+500.], axis=1))

    canvas = Image.new("RGB", (W*AA, H*AA), LAND)
    pen = ImageDraw.Draw(canvas)

    def line(points, color, width=1):
        pen.line([pt(*p) for p in points], fill=color, width=round(width*AA), joint="curve")

    def label(x, y, msg, size=19, color=WHITE, bold=False, align="lm", stroke=0):
        pen.text(pt(x, y), msg, font=font(size, bold), fill=color, anchor=align,
                 stroke_width=stroke*AA, stroke_fill=INK)

    def circle(x, y, radius, color):
        pen.ellipse([pt(x-radius, y-radius), pt(x+radius, y+radius)], fill=color)

    def number(x, y, color, n):
        circle(x, y, 21, INK)
        circle(x, y, 17, color)
        label(x, y, str(n), 21, INK, True, "mm")

    def key(x, y, color):
        p = np.array([[0., -10.], [10., 0.], [0., 10.], [-10., 0.]])
        for k, c in ((1.28, INK), (1., color), (.55, INK)):
            pen.polygon([pt(*a) for a in p*k+[x, y]], fill=c)

    osm = json.loads((data/"osm.json").read_bytes())
    world = json.loads((data/"runtime/world.json").read_bytes())
    for zone in osm["forest"]:
        pen.polygon([pt(e-510, s+500) for e, s in zone], fill="#203736")
    for x in range(90, 1060, 100):
        line([(x, 124), (x, 874)], "#263642")
    for y in range(200, 875, 100):
        line([(32, y), (1060, y)], "#263642")
    corners = np.array([[-1, -1], [1, -1], [1, 1], [-1, 1]])*.5
    for e, s, a, b, angle in osm["B"]:
        if 492 < e < 1620 and abs(s) < 420:
            c, h = np.cos(angle), np.sin(angle)
            box = (corners*[a, b])@np.array([[c, -h], [h, c]])+[e-510, s+500]
            pen.polygon([pt(*p) for p in box], fill="#394d5b")
    for road in world["roads"]:
        line([(-y*.01-510, x*.01+500) for x, y in road], "#566c79", 5)

    # На совпадающих отрезках линии разнесены на 10–14 пикселей, как на схеме метро.
    # Маркеры ДК и финиша показывают точные координаты стоянок.
    origins = [r.copy() for r in tracks]
    for i, points in enumerate(tracks):
        x, y = points.T
        offset = (0., 10., -10.)[i]
        if i == 1:
            offset += 4.*np.clip((x-792.)/38., 0., 1.)*np.clip((y-560.)/18., 0., 1.)
        dist = np.minimum(np.linalg.norm(points-points[0], axis=1), np.linalg.norm(points-points[-1], axis=1))
        amount = offset*np.minimum(dist/28., 1.)
        bend = np.clip((x-933.)/14., 0., 1.)*np.clip((600.-y)/28., 0., 1.)
        y += amount*(1.-bend)
        x -= amount*bend

    for color, points in zip(PAINT, tracks):
        line([*points[::5], points[-1]], INK, 10)
        line([*points[::5], points[-1]], color, 6)
    for i, anchors in enumerate([[(392, 564), (694, 575)], [(250, 671), (340, 775), (471, 660)],
                                 [(470, 407), (518, 251), (650, 249), (820, 573)]]):
        r = tracks[i]
        for x, y in anchors:
            j = int(np.linalg.norm(r-[x, y], axis=1).argmin())
            d = r[j+25]-r[j-25]
            d /= np.linalg.norm(d)
            v = np.array([-d[1], d[0]])
            line([r[j]-5*d+6*v, r[j]+3*d, r[j]-5*d-6*v], INK, 3)

    for i, (turn, gate) in enumerate([((590, 572), (865, 585)), ((243, 651), (393, 770)), ((470, 484), (957, 554))]):
        r = origins[i]
        pos = [np.linalg.norm(r-p, axis=1).argmin() for p in [turn, gate]]
        assert pos[0] < pos[1]
        assert np.linalg.norm(r[pos[0]]-turn) < 1. and np.linalg.norm(r[pos[1]]-gate) < 1.
        key(*tracks[i][pos[0]], PAINT[i])
        number(*tracks[i][pos[1]], PAINT[i], i+1)

    for x, y, text, color in [
        (558, 199, "Южная ул.", PAINT[2]), (749, 248, "Майский пер.", PAINT[2]),
        (310, 806, "ул. Прокатова", PAINT[1]), (591, 539, "ул. Энергетиков", PAINT[0]),
        (787, 630, "Пост №3", PAINT[0]), (355, 734, "Бугор", PAINT[1]), (865, 530, "Боксы", PAINT[2])]:
        label(x, y, text, 18, color, True, stroke=3)
    for ident, text, dx, dy in [("церковь", "Церковь", 19, 3), ("црб", "Больница", 13, 0),
                                ("азс", "АЗС", 19, -8)]:
        p = next(q for q in world["poi"] if q["id"] == ident)
        s, w = p["position"][:2]
        x, y = -w*.01-510, s*.01+500
        circle(x, y, 6, INK)
        circle(x, y, 4, LIGHT)
        label(x+dx, y+dy, text, 16, LIGHT, stroke=3)

    for p in (origins[0][0], origins[0][-1]):
        circle(*p, 15, INK)
        circle(*p, 11, WHITE)
        circle(*p, 6, INK)
    label(71, 497, "ДК", 25, WHITE, True, stroke=3)
    label(925, 364, "Окраина", 22, WHITE, True, "rm", 3)
    label(925, 392, "Молодёжная ул.", 17, LIGHT, False, "rm", 3)
    line([(70, 819), (70, 827), (170, 827), (170, 819)], LIGHT, 2)
    label(120, 804, "100 м", 17, WHITE, False, "mm", 2)
    label(87, 179, "С", 18, WHITE, True, "mm", 2)
    pen.polygon([pt(87, 197), pt(78, 229), pt(87, 221), pt(96, 229)], fill=WHITE)

    for a, b in [((0, 0), (W, 128)), ((0, 865), (W, H)),
                 ((0, 0), (32, H)), ((1056, 0), (W, H))]:
        pen.rectangle([pt(*a), pt(*b)], fill=INK)
    pen.rectangle([pt(32, 128), pt(1056, 865)], outline=FRAME, width=AA)
    label(36, 33, "ПОСАДКА 35    /    ХАРОВСК    /    ГЛАВА IV", 17, PAINT[0], True)
    label(34, 83, "81    До границы района", 42, WHITE, True)
    label(1474, 80, "Читырка    /    Три пути от ДК", 22, LIGHT, True, "rm")
    notes = [
        ("Объездная", "Снимок из зала даёт минуту", "на проезд до перекрытия.", "Опоздал — смени водителя", "в укрытии после поста."),
        ("Через дворы", "Сбавь ход перед бугром.", "Поднял подвеску или сберёг", "письмо Антона? Можно пройти", "быстрее и не задеть порог."),
        ("Гаражный ряд", "Оторвись от патруля и встань", "у бокса. У кого-то есть ключ.", "Других узнают по сигналу", "или условному стуку.")]
    for i, ((title, *lines), row, color) in enumerate(zip(notes, rows, PAINT)):
        y = 128+246*i
        line([(1096, y), (1474, y)], FRAME)
        number(1113, y+40, color, i+1)
        label(1149, y+40, title, 24, WHITE, True)
        label(1096, y+88, f"{float(row['metres'])/1000:.2f} км".replace(".", ","), 24, color, True)
        for j, text in enumerate(lines):
            assert pen.textlength(text, font(21, False)) <= 378*AA
            label(1096, y+128+27*j, text, 21, LIGHT)
    key(50, 900, WHITE)
    label(75, 900, "Начало погони", 18)
    number(294, 900, WHITE, 1)
    label(322, 900, "Точка действия", 18)
    label(535, 900, "На общих улицах линии разнесены для читаемости.", 17, DIM)
    label(34, 945, "Данные проекта P35M и world.json    /    © Участники OpenStreetMap, ODbL 1.0", 17, DIM)
    label(1473, 945, "Схема по телеметрии C++ и Python  ·  Вне UE", 17, LIGHT, True, "rm")
    small = canvas.resize((W, H), Image.Resampling.LANCZOS)
    path = folder/"Line.jpg"
    for q in range(90, 69, -2):
        small.save(path, quality=q, optimize=True)
        if path.stat().st_size < 180*1024:
            break
    assert path.stat().st_size < 180*1024
    print(path.name, path.stat().st_size, "bytes, JPEG", q)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("data", type=Path)
    parser.add_argument("folder", type=Path)
    args = parser.parse_args()
    draw(args.data, args.folder)
