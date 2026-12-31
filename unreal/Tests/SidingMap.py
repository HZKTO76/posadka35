"""Схема по двум проверенным траекториям из SidingRoad.py. Север сверху."""
import csv
from pathlib import Path
import sys


def read(root, key):
    with (root / f"siding-{key}.csv").open(encoding="utf-8", newline="") as file:
        return list(csv.DictReader(file))


def draw(root):
    routes = read(root, "road")
    paths = read(root, "path")
    checks = read(root, "crossing")
    stops = read(root, "stops")
    assert len(routes) == len(checks) == 2
    out = ['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1152 662" width="1152" height="662">',
           '<title>Два пути от мастерской Мамы к Дюше</title>',
           '<rect width="1152" height="662" fill="#0b1720"/>',
           '<g font-family="DejaVu Sans, sans-serif" fill="#fffaf1">']
    light, dim, amber, mint = "#fffaf1", "#afc1ce", "#ffc672", "#80e5c5"

    def label(x, y, value, size=16, color=light, bold=False):
        out.append(f'<text x="{x}" y="{y}" fill="{color}" font-size="{size}" '
                   f'font-weight="{700 if bold else 400}">{value}</text>')

    def xy(x, y):
        return 420-.765*(y+56), 325+.765*(x-110)

    def mark(p, color):
        x, y = p
        out.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="8" stroke="{color}" stroke-width="3" fill="#0b1720"/>')

    def line(points, color, width):
        pairs = " ".join(f"{x:.1f},{y:.1f}" for x, y in points)
        out.append(f'<polyline points="{pairs}" stroke="{color}" stroke-width="{width}" '
                   'fill="none" stroke-linejoin="round" stroke-linecap="round"/>')

    label(30, 44, "46    /    Старая смена", 28, light, True)
    label(817, 39, "ХАРОВСК     /     ПУСТОРАМЕНСКАЯ", 15, mint, True)
    for v in range(-200, 401, 100):
        line([xy(v, 440), xy(v, -541)], "#1b303c", 1)
    for v in range(-500, 401, 100):
        line([xy(-200, v), xy(422, v)], "#1b303c", 1)
    points = {}
    for route, color, width in (("Station", amber, 8), ("Direct", mint, 4)):
        path = [xy(float(r["x_m"]), float(r["y_m"])) for r in paths if r["route"] == route]
        points[route] = path
        line(path, color, width)
    for i in (0, -1):
        assert points["Station"][i] == points["Direct"][i]
        mark(points["Direct"][i], mint)
    mark(max(points["Station"], key=lambda p: p[1]), amber)
    rails = read(root, "rails")
    cross = xy(sum(float(r["x_m"]) for r in rails)/4, sum(float(r["y_m"]) for r in rails)/4)
    mark(cross, light)
    label(405, 184, "Мастерская Мамы", 18, light, True)
    label(241, 277, "Дюша", 18, mint, True)
    label(39, 257, "Переезд", 17, light)
    label(109, 551, "Разворот у вокзала", 17, amber)
    line([(626, 530), (702.5, 530)], dim, 3)
    label(640, 518, "100 м", 16, dim)
    label(776, 132, "С", 15, dim, True)
    line([(782, 145), (782, 170)], dim, 2)
    line([(776, 152), (782, 145), (788, 152)], dim, 2)
    for i, (title, data, color) in enumerate(zip(["Напрямую", "Через вокзал"], routes, [mint, amber])):
        y = 121+134*i
        label(840, y, title, 19, color, True)
        km = float(data["total_m"])/1000
        label(840, y+37, f'{km:.3f} км'.replace(".", ","), 24, light, True)
        label(840, y+67, "Без пересечения путей" if not i else "Дважды через переезд", 16, dim)
    line([(840, 369), (1116, 369)], "#314350", 2)
    label(840, 410, "Обочина у путей", 18, light, True)
    label(840, 442, f"{len(stops)} положений Читырки", 16, dim)
    label(840, 470, "Радиус остановки 1,3 м", 16, dim)
    label(840, 511, "Передай руль Царёву", 16, mint)
    label(840, 536, "и опусти стекло.", 16, mint)
    label(30, 601, "Данные дорог © участники OpenStreetMap, ODbL 1.0", 14, dim)
    label(30, 629, "Схема по P35M и TrafficGround   /   Без движущегося транспорта   /   Вне UE", 15, dim)
    out.append("</g></svg>")
    (root / "Siding.svg").write_text("\n".join(out)+"\n", encoding="utf-8")


if __name__ == "__main__":
    draw(Path(sys.argv[1]))
