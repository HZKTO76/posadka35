"""Из unreal/ записать CSV и собрать схему:
./PursuitTeam Content/PosadkaData/runtime/traffic.bin Docs/Intercept.csv
python3 Docs/Intercept.py
"""
from pathlib import Path
import struct

import matplotlib
matplotlib.use("Agg")
from matplotlib import pyplot as plt
from matplotlib.patches import Circle
import numpy as np


def roads(path):
    # Записи P35T версии 1 из PosadkaTraffic::Decode. В карте нужны только оси полос.
    with path.open("rb") as source:
        magic, version, count = struct.unpack("<4sII", source.read(12))
        assert magic == b"P35T" and version == 1
        for _ in range(count):
            n, loop = struct.unpack("<II", source.read(8))
            points = [(x, y) for x, y, *_ in struct.iter_unpack("<fffII", source.read(n * 20))]
            if loop:
                points.append(points[0])
            yield np.asarray(points).T


def fmt(number, digits=2):
    return f"{number:.{digits}f}".replace(".", ",")


base = Path(__file__).resolve().parent
r = np.genfromtxt(base / "Intercept.csv", names=True, delimiter=",", dtype=None, encoding="utf8")
t = r["seconds"]
nx, ny = r["node_x"][0], r["node_y"][0]
ink, muted, line = "#1A2A41", "#53677C", "#DBE3EC"
colors = {"u0": "#345DBE", "player": "#007B73", "u1": "#B64C00", "u2": "#8C398F"}
labels = {"u0": "Ведущий", "player": "Игрок", "u1": "Перехват", "u2": "Прикрытие"}
for i, role in enumerate(["contact", "intercept", "cover"]):
    assert (r[f"u{i}_role"][1:] == role).all()
    assert not r[f"u{i}_overlap_m"].any()
dist = {tag: np.hypot(r[tag+"_x"] - nx, r[tag+"_y"] - ny) for tag in colors}
enter = np.flatnonzero(dist["u1"] < 8)[0]
near = np.argmin(dist["u1"])
assert len(t) == 541 and dist["player"][-1] < .01
plt.rcParams.update({"font.size": 11, "text.color": ink, "axes.edgecolor": line,
                     "xtick.color": muted, "ytick.color": muted,
                     "axes.spines.top": False, "axes.spines.right": False,
                     "axes.spines.left": False, "lines.linewidth": 2.5})
fig = plt.figure(figsize=(14, 8.65), dpi=112)
fig.text(.044, .931, "Перехват в Харовске на перекрёстке № 50", fontsize=23, weight="bold")
fig.text(.045, .885, "Три звезды   •   Скорость игрока 43,2 км/ч   •   Сухое покрытие   •   60 кадров/с",
         color=muted, fontsize=13)
fig.text(.046, .816, f"Положение машин через {fmt(t[enter])} с", fontsize=15, weight="bold")
left = fig.add_axes((.062, .173, .419, .61), aspect="equal")
left.set(xlim=(-25, 162), ylim=(127, 318), facecolor="#F6F8FB")
left.set_xticks([0, 40, 80, 120, 160], ["0", "40", "80", "120", "160"])
left.set_yticks([140, 180, 220, 260, 300])
left.tick_params(length=0, pad=7)
left.spines["bottom"].set_visible(False)
left.set_xlabel("X, м", loc="right", labelpad=-2, color=muted)
left.set_ylabel("Y, м", loc="top", labelpad=1, color=muted)
for x, y in roads(base.parent / "Content/PosadkaData/runtime/traffic.bin"):
    left.plot(x, y, lw=8.5, color="#DCE4ED")
left.add_patch(Circle((nx, ny), 8, ec=ink, fc="white", lw=1.2, ls="--", zorder=3))
left.plot(nx, ny, marker="+", ms=9, mew=1.6, color=ink, zorder=5)
left.text(nx, ny-17, "Радиус 8 м", ha="center", fontsize=10)
caption = {"u0": (13, 304), "player": (23, 266), "u1": (-11, 139), "u2": (109, 180)}
for key, color in colors.items():
    x, y = r[key+"_x"], r[key+"_y"]
    # Игрок и ведущий движутся по одной полосе. Оставляем видны оба следа.
    left.plot(x[:enter+1], y[:enter+1], color=color, linewidth=5 if key == "u0" else 2.6, zorder=4)
    left.plot(x[enter:], y[enter:], color=color, ls=(0, (3, 3)), lw=1.8, alpha=.8, zorder=4)
    left.scatter(x[0], y[0], color="white", edgecolor=color, s=40, lw=1.8, zorder=5)
    left.scatter(x[enter], y[enter], color=color, edgecolor="white", lw=1.5, s=95, zorder=6)
    left.text(*caption[key], labels[key], color=color, weight="bold")
fig.text(.046, .098, f"Кружки — старт, точки — машины через {fmt(t[enter])} с, пунктир — дальнейший путь.",
         color=muted, fontsize=10.3)

fig.text(.525, .816, "Расстояние до точки узла, м", weight="bold", fontsize=15)
right = fig.add_axes((.56, .514, .394, .256))
right.set(xlim=(0, 9), ylim=(-5, 154))
right.set_xticks(range(10))
right.set_yticks([0, 35, 70, 105, 140])
right.set_xlabel("Время, с", loc="right", color=muted)
right.tick_params(length=0, pad=6)
right.grid(axis="y", color=line, lw=.8)
right.axvline(t[enter], lw=1.4, color=muted, ls=":")
right.text(t[enter]+.12, 137, fmt(t[enter])+" с", color=muted, fontsize=10)
for key, color in colors.items():
    right.plot(t, dist[key], color=color, lw=2.2)
    right.scatter(t[enter], dist[key][enter], color=color, ec="white", lw=.9, s=50, zorder=5)
for y, i, text, detail, color in [
        (.383, enter, "Перехватчик входит в радиус 8 м",
         f"Игроку остаётся {fmt(dist['player'][enter], 1)} м до точки узла.", colors["u1"]),
        (.28, near, "Перехватчик у центра перекрёстка",
         f"Минимальное расстояние до точки узла — {fmt(dist['u1'][near])} м.", colors["u1"]),
        (.177, -1, "Игрок доезжает до перекрёстка",
         f"Ведущий в {fmt(dist['u0'][-1], 1)} м позади. Прикрытие в {fmt(dist['u2'][-1], 1)} м сбоку.\n"
         "За 9 секунд габариты машин не пересеклись.", colors["player"])]:
    fig.text(.525, y, fmt(t[i])+" с", fontsize=12.7, weight="bold", color=color)
    fig.text(.596, y, text, fontsize=12.7, weight="bold")
    fig.text(.525, y-.034, detail, fontsize=11.4, va="top", color=muted, linespacing=1.3)
fig.text(.045, .033, "Источник — автономный C++ тест PursuitTeam.cpp и полосы traffic.bin.  Схема по Intercept.csv.  "
         "Игрок движется по заданной траектории.  UE 5.6 не запускался.", color=muted, fontsize=10.3)
fig.savefig(base / "Intercept.png")
