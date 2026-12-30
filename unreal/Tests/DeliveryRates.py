"""Сверка развоза на трёх частотах и график пробы крепления."""
import csv
from collections import defaultdict
from pathlib import Path
import sys

root = Path(sys.argv[1])


def read(key):
    with (root / f"delivery-{key}.csv").open(encoding="utf-8") as f:
        return list(csv.DictReader(f))


hz = {"30", "60", "120"}
groups = defaultdict(set)
runs = read("runs")
for row in runs:
    rate = row.pop("hz")
    groups[tuple(row.values())].add(rate)
    assert row["driver36"] == "1" and int(row["slot"]) <= 128
    assert int(row["stops"]) == (2 if row["plan"] == "3" else 1)
    assert int(row["repairs"]) == int(row["rough"])*int(row["stops"])
    if row["plan"] == "3":
        assert row["relay"] == row["rescue"] == "1"
assert len(runs) == 108 and len(groups) == 36 and all(v == hz for v in groups.values())
assert sum(int(r["repairs"]) for r in runs) == 60
views = read("directions")
assert len(views) == 36
for row in views:
    assert int(row["pins"]) == (3 if row["plan"] == "3" else 2)
    assert int(row["bearings"]) == 32*int(row["pins"])

road = read("playback")
assert len(road) == 9
for plan in ("1", "2", "3"):
    peaks = {r["hz"]: float(r["peak_filtered_mps2"]) for r in road if r["plan"] == plan}
    assert peaks.keys() == hz and max(peaks.values()) < 3.51
    assert max(peaks.values())-min(peaks.values()) < .001

cargo = defaultdict(dict)
for row in read("cargo"):
    t = row["time_s"]
    key = row["trial"], t
    cargo[key][row["hz"]] = row
assert len(cargo) == 7*61
for key, values in cargo.items():
    assert values.keys() == hz
    assert len({v["loose"] for v in values.values()}) == 1
    filtered = [float(v["filtered_mps2"]) for v in values.values()]
    assert max(filtered) - min(filtered) < .002
    if key[0] == "turn_left":
        assert values["60"]["filtered_mps2"] == cargo["turn_right", key[1]]["60"]["filtered_mps2"]

print("DeliveryRates:", len(groups), "x 3 trips,", len(views), "HUD cases,",
      sum(int(r["frames"]) for r in views), "HUD frames,",
      sum(int(r["frames"]) for r in road), "speed samples")

# Кривые из CSV в общих точках времени. Обе стороны поворота совпадают.
svg = ['<svg xmlns="http://www.w3.org/2000/svg" width="972" height="432" viewBox="0 0 972 432">',
       '<title>№35 · Нагрузка на стропы в повороте при 36 км/ч</title>',
       '<rect width="972" height="432" fill="#0b151f"/>',
       '<g font-family="DejaVu Sans, sans-serif">']
white, gray, red, mint, gold = "#f4f6f7", "#afc1ce", "#ff8779", "#79e4c1", "#ffcb80"


def text(x, y, s, size=15, color=white, weight=400, align="start"):
    svg.append(f'<text x="{x}" y="{y}" font-size="{size}" fill="{color}" '
               f'font-weight="{weight}" text-anchor="{align}">{s}</text>')


def curve(points, color="#2c3c49", width=1, dash="none"):
    pairs = " ".join(f"{x:.1f},{y:.1f}" for x, y in points)
    svg.append(f'<polyline points="{pairs}" fill="none" stroke="{color}" '
               f'stroke-width="{width}" stroke-dasharray="{dash}"/>')


text(30, 42, "35   /   Как держатся стойки в повороте", 25, white, 700)
text(944, 42, "36 км/ч    ·    30 / 60 / 120 Гц", 16, mint, align="end")
text(30, 78, "Ускорение после фильтра, м/с²", 15, gray)
for a in (0, 2.5, 5, 7.5, 10):
    y = 332-22*a
    text(59, y+5, f"{a:g}".replace(".", ","), 14, gray, align="end")
    curve([(69, y), (643, y)])
for t in (0, .5, 1, 1.5, 2):
    x = 69+287*t
    text(x, 358, (f"{t:g}".replace(".", ",")+" с"), 14, gray, align="middle")
    curve([(x, 100), (x, 332)])
curve([(69, 167), (643, 167)], gold, 2, "5 5")
for event, color in [("wide", mint), ("turn_left", red)]:
    data = [row["60"] for (trial, _), row in cargo.items() if trial == event]
    pts = [(69+287*float(v["time_s"]), 332-22*float(v["filtered_mps2"])) for v in data]
    curve(pts, color, 3)
    if event == "turn_left":
        x, y = next(p for p, v in zip(pts, data) if v["loose"] == "1")
        svg.append(f'<circle cx="{x:.2f}" cy="{y:.2f}" r="5" fill="{white}"/>')
text(677, 117, "Радиус 10 м", 19, red, 700)
text(677, 143, "Нужно подтянуть ремень", 15)
text(677, 197, "Порог 7,5 м/с²", 17, gold, 700)
text(677, 222, "Игровая настройка", 15, gray)
text(677, 270, "Радиус 20 м", 19, mint, 700)
text(677, 296, "Можно ехать дальше", 15)
text(30, 406, "Стенд C++   /   Вход в поворот на 0,5 с, выход на 1,5 с.   Данные DeliveryCargo, вне UE.", 15, gray)
svg.append("</g></svg>")
(root/"delivery-turn.svg").write_text("\n".join(svg)+"\n", encoding="utf-8")
