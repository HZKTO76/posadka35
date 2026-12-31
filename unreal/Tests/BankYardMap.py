"""№53. Карта прогона из CSV BankYardRoad.py и города из проекта.
  python3 -B Tests/BankYardMap.py Content/PosadkaData Saved/BankYard
Поворот карты на 90° по часовой стрелке сохраняет географические пропорции.
"""
import csv
import json
from pathlib import Path
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont
from TrafficEndSurface import paving


S = 2
WIDTH, HEIGHT = 1360, 955
M = 2.98
PAPER, DIM = "#f4f7f9", "#afc6d1"
INK, LAND = "#0c1823", "#142733"
SHORT, LONG = "#ffb254", "#57e2d7"


def screen(xy):
    # В координатах UE юг направлен по X, запад по Y. Север на карте справа.
    return np.array([466., 239.])-M*xy


def pixel(p):
    return tuple(int(round(x*S)) for x in p)


def number(n, decimals=1):
    return f"{n:,.{decimals}f}".replace(",", " ").replace(".", ",")


def draw(data, out):
    world = json.loads((data/"runtime/world.json").read_bytes())
    city = json.loads((data/"osm.json").read_bytes())
    image = Image.new("RGB", (S*WIDTH, S*HEIGHT), LAND)
    pen = ImageDraw.Draw(image)

    def text(p, words, size=19, colour=PAPER, anchor="lm", bold=False, halo=0):
        font = ImageFont.truetype("DejaVuSans"+("-Bold" if bold else "")+".ttf", size*S)
        pen.text(pixel(p), words, font=font, fill=colour, anchor=anchor,
                 stroke_width=halo*S, stroke_fill=INK)

    def line(points, colour, width=1):
        pen.line([pixel(p) for p in points], fill=colour, width=width*S, joint="curve")

    def dot(p, radius, colour):
        pen.ellipse([pixel(np.array(p)-radius), pixel(np.array(p)+radius)], fill=colour)

    def box(x, y, w, h, colour):
        pen.rectangle([pixel((x, y)), pixel((x+w, y+h))], fill=colour)

    def pin(pos, label, colour, delta, anchor="mm"):
        end = pos+delta
        line([pos, end], INK, 5)
        line([pos, end], colour, 2)
        dot(pos, 11, INK)
        dot(pos, 8, colour)
        dot(pos, 3, INK)
        text(end, label, 21, colour, anchor, True, 5)

    # Полотно из треугольников города, включая реальный съезд на грунт во дворе.
    rect = np.array([[-310., -205.], [163., 55.]])
    parts, = paving(world, [(rect, None)], [data/"meshes"])
    for mat, tri in parts:
        if mat in (63, 75):
            pen.polygon([pixel(p) for p in screen(tri[:, :2])], fill="#37515e" if mat == 63 else "#42575d")
    for east, south, w, h, a in city["B"]:
        x, y = screen(np.array([south, -east]))
        if -80 <= x <= WIDTH+80 and 20 <= y <= 880:
            u = .5*M*w*np.array([np.sin(a), np.cos(a)])
            v = .5*M*h*np.array([-np.cos(a), np.sin(a)])
            q = np.array([x, y])
            pen.polygon([pixel(p) for p in [q+u+v, q-u+v, q-u-v, q+u-v]],
                        fill="#213e4d", outline="#2b4d5c", width=2*S)

    with (out/"bank-yard-road.csv").open(encoding="utf-8") as src:
        stats = {r["part"]:r for r in csv.DictReader(src) if r["hz"] == "120"}
    paths = {}
    for name, row in stats.items():
        samples = np.loadtxt(out/f"bank-yard-{name.lower()}-120.csv", delimiter=",", skiprows=1)
        assert len(samples) == int(row["frames"]) and abs(samples[-1, 0]-float(row["moving_s"])) < .00001
        paths[name] = samples
    short, long = paths["Across"], paths["Around"]
    assert np.allclose(short[[0, -1], 1:3], long[[0, -1], 1:3], atol=.001)
    assert np.allclose(paths["Approach"][-1, 1:3], short[0, 1:3], atol=.001)

    def marker(path, goal):
        d = np.linalg.norm(path[:, 1:3]-goal, axis=1)
        assert d.min() < .1
        return screen(path[d.argmin(), 1:3])

    def trace(xy, colour, arrows):
        pts = screen(xy)
        xy_line = np.vstack([pts[::6], pts[-1]])
        line(xy_line, INK, 13)
        line(xy_line, colour, 7)
        for goal in arrows:
            i = np.linalg.norm(xy-goal, axis=1).argmin()
            tangent = pts[i+24]-pts[i-24]
            u = tangent/np.linalg.norm(tangent)
            v = np.array([-u[1], u[0]])
            tip = pts[i]+5*u
            stroke = [tip-11*u-8*v, tip, tip-11*u+8*v]
            line(stroke, INK, 8)
            line(stroke, PAPER, 4)

    trace(long[:, 1:3], LONG, [(90., -54.), (18., 9.), (-132., -1.), (-229., -36.)])
    trace(short[:, 1:3], SHORT, [(49., -116.), (-60., -127.), (-170., -148.), (-216., -120.)])
    # Одинаковые отрезки соединяют обе линии у развилки и на финише.
    n = min(len(short), len(long))
    starts = np.linalg.norm(short[:n, 1:3]-long[:n, 1:3], axis=1)
    ends = np.linalg.norm(short[-n:, 1:3]-long[-n:, 1:3], axis=1)
    trace(short[:np.flatnonzero(starts > .55)[0], 1:3], PAPER, [])
    trace(short[-n+np.flatnonzero(ends > .55)[-1]+1:, 1:3], PAPER, [])
    pin(screen(short[0, 1:3]), "Развилка", PAPER, [28, 18], "lm")
    pin(screen(short[-1, 1:3]), "Банк", PAPER, [41, -34], "lm")
    pin(marker(short, [-216., -132.]), "Ремонт", SHORT, [-61, -49], "rm")
    pin(marker(long, [-36.95, 5.95]), "Октябрьская ул.", LONG, [0, -59])
    text((612, 552), "Ленинградская ул.", 19, SHORT, "mm", True, 4)
    text((236, 379), "Советская ул.", 18, DIM, "lm", False, 4)
    for poi in world["poi"]:
        label = {"площадь":"Октябрьская пл.", "админ":"Администрация"}.get(poi["id"])
        if label:
            p = screen(.01*np.array(poi["position"][:2]))
            dot(p, 6, INK)
            dot(p, 4, PAPER)
            text(p+[-16., 0.], label, 17, DIM, "rm", False, 4)

    # Север вправо. Масштабная линейка на том же преобразовании, что обе траектории.
    line([(43, 138), (101, 138)], PAPER, 3)
    line([(85, 130), (102, 138), (85, 146)], PAPER, 3)
    text((116, 138), "С", 19, PAPER, "lm", True)
    x2 = 43+50*M
    line([(43, 767), (43, 759), (x2, 759), (x2, 767)], PAPER, 3)
    text((x2+12, 762), "50 м", 17, PAPER, "lm", False, 3)

    def result(name):
        row = stats[name]
        return number(float(row["total_m"]))+" м   ·   "+number(float(row["moving_s"]))+" с"

    box(0, 0, WIDTH, 99, INK)
    text((40, 30), "ХАРОВСК    /    МИССИЯ 53    /    УТЮГ", 16, LONG, "lm", True)
    text((38, 67), "Низко пошёл", 36, PAPER, "lm", True)
    text((1320, 30), "ОТ ГАРАЖА ДО РАЗВИЛКИ", 16, DIM, "rm", True)
    text((1320, 66), result("Approach"), 25, PAPER, "rm", True)
    box(0, 790, WIDTH, HEIGHT-790, INK)
    for x, colour, name, title in [(40, SHORT, "Across", "Через двор"), (520, LONG, "Around", "В объезд")]:
        box(x, 816, 6, 60, colour)
        text((x+19, 828), title, 20, colour, "lm", True)
        text((x+19, 864), result(name), 25, PAPER, "lm", True)
    diff = float(stats["Around"]["moving_s"])-float(stats["Across"]["moving_s"])
    work = np.linalg.norm(short[:, 1:3]-[-216., -132.], axis=1) < 10.
    text((1320, 828), "На ремонте "+number(short[work, 4].max(), 0)+" км/ч", 19, DIM, "rm")
    text((1320, 864), "Через двор на "+number(diff)+" с быстрее", 22, SHORT, "rm", True)
    line([(40, 897), (1320, 897)], "#354b58")
    text((40, 925), "Тест вне UE   ·   Траектории 120 Гц по P35M без трафика   ·   Время в движении", 16, DIM)
    text((1320, 925), "© участники OpenStreetMap   ·   ODbL 1.0", 16, DIM, "rm")
    dest = out/"BankYardMap.jpg"
    preview = image.resize((WIDTH, HEIGHT), Image.Resampling.LANCZOS)
    preview.save(dest, optimize=True, quality=91, subsampling=0)
    assert dest.stat().st_size < 260_000
    print(dest, dest.stat().st_size)


if __name__ == "__main__":
    draw(Path(sys.argv[1]), Path(sys.argv[2]))
