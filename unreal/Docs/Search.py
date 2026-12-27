"""Схема двух заездов. Обновить из unreal/ после записи CSV тестом PursuitVisibility."""
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
from matplotlib import pyplot as plt
from matplotlib.patches import Rectangle
import numpy as np

base = Path(__file__).resolve().parent
r = np.genfromtxt(base / "Search.csv", delimiter=",", names=True)
t = r["seconds"]
first = np.flatnonzero(r["a_visible"] == 0)[0]
turn = np.flatnonzero(r["b_y"] > r["a_y"])[0] - 1
eight = np.argmin(abs(t - 8))
apart = np.hypot(r["a_x"] - r["b_x"], r["a_y"] - r["b_y"])
delta = max(np.hypot(r[f"a{i}_x"] - r[f"b{i}_x"], r[f"a{i}_y"] - r[f"b{i}_y"])[:-1].max()
            for i in range(3))
assert r["a_visible"][-1] and not r["b_visible"][-1] and delta == 0


def number(value, precision=2):
    return f"{value:.{precision}f}".replace(".", ",")


ink, muted, line = "#1A2A41", "#53677C", "#DBE3EC"
green, blue, orange = "#007B73", "#345DBE", "#BB5400"
plt.rcParams.update({"font.size": 11, "text.color": ink, "axes.edgecolor": line,
                     "xtick.color": muted, "ytick.color": muted,
                     "axes.spines.top": False, "axes.spines.right": False,
                     "axes.spines.left": False, "lines.linewidth": 2.5})
fig = plt.figure(figsize=(14, 9), dpi=112)
fig.text(.044, .933, "ДПС теряет игрока за зданием", fontsize=24, weight="bold")
fig.text(.045, .89, "Два заезда с одной точки   •   Три звезды   •   43,2 км/ч   •   Сухое покрытие   •   60 кадров/с",
         color=muted, fontsize=13)

# Размеры квартала и корпуса из Quarter() и Building(), в метрах.
ax = fig.add_axes((.044, .39, .59, .47), aspect="equal")
ax.set(xlim=(292, 579), ylim=(-21, 126), facecolor="#F4F7FA")
ax.set_xticks([])
ax.set_yticks([])
ax.spines["bottom"].set_visible(False)
for x, y, w, h in [(290, -4, 290, 8), (290, 32, 290, 11.5), (428, 36, 8, 100), (548, -25, 8, 160)]:
    ax.add_patch(Rectangle((x, y), w, h, color="#E4EAF2"))
ax.add_patch(Rectangle((382, 9), 119, 22, color="#AAB9CB"))
ax.text(441.5, 20, "Здание", weight="bold", ha="center", va="center")
ax.plot([304, 354], [100, 100], marker="|", color=muted, lw=1.5)
ax.text(329, 105, "50 м", ha="center", color=muted)
ax.plot(r["a_x"][:turn+1], r["a_y"][:turn+1], color=ink)
ax.scatter(360, 36, color=ink, zorder=4)
ax.text(354, 34, "Старт", ha="right", weight="bold")
for run, color in [("a", green), ("b", orange)]:
    x, y = r[run+"_x"][turn:], r[run+"_y"][turn:]
    ax.plot(x, y, color=color)
    ax.scatter(x[-1], y[-1], color=color, s=60, zorder=5)
ax.text(442, 105, "Б  ·  во двор", weight="bold", color=orange)
ax.text(490, 45, "А  ·  прямо", ha="center", weight="bold", color=green)
px, py = r["a_last_x"][first], r["a_last_y"][first]
ax.scatter(px, py, s=85, color="white", edgecolor=blue, linewidth=2, zorder=6)
ax.annotate("Последняя отметка", (px, py+3), (372, 66), color=blue, ha="center",
            arrowprops=dict(arrowstyle="-", color=blue, lw=1.3))
for i in range(3):
    x, y = r[f"a{i}_x"], r[f"a{i}_y"]
    ax.plot(x, y, color=blue, lw=1.8)
    ax.scatter(x[-1], y[-1], marker="s", s=63, color=blue, edgecolor="white", zorder=5)
ax.text(539, -13, "Экипажи ДПС", ha="center", weight="bold", color=blue)
# Видимость измеряется в начале шага, до движения патруля.
ax.plot([r["a_x"][-1], r["a0_x"][-2]], [r["a_y"][-1], r["a0_y"][-2]],
        ls="--", color=blue, lw=1.4)
ax.text(533, 23, "Обзор", color=blue, fontsize=10)

for y, i, title, body in [
        (.81, first, "Потеря контакта", f"ДПС помнит точку X = {number(px, 1)} м."),
        (.693, turn, "Развилка", "Маршруты А и Б расходятся за зданием."),
        (.576, eight, f"Между маршрутами {number(apart[eight], 1)} м",
         "Все три экипажа едут одинаково\nв обоих заездах."),
        (.448, -1, "ДПС снова видит А", "В заезде Б поиск продолжается.")]:
    fig.text(.658, y, number(t[i])+" с", color=blue, fontsize=13, weight="bold")
    fig.text(.74, y, title, fontsize=13, weight="bold")
    fig.text(.658, y-.026, body, va="top", fontsize=11.5, color=muted, linespacing=1.3)

fig.text(.045, .334, "Координата X игрока и последней отметки ДПС, м", weight="bold", fontsize=14)
ax = fig.add_axes((.078, .135, .88, .17))
ax.set(xlim=(0, t[-1]+.22), ylim=(344, 510))
ax.set_xticks([0, t[first], t[turn], 6, 8, 10, t[-1]], ["0", number(t[first], 1), "4", "6", "8", "10", number(t[-1])+" с"])
ax.set_yticks([360, 400, 440, 480])
ax.grid(axis="y", color=line, lw=.7)
ax.tick_params(length=0, pad=8)
ax.axvspan(t[first], t[-1], color="#F4F7FA", zorder=-2)
for x in [t[first], t[turn], t[-1]]:
    ax.axvline(x, color="#B0BED1", lw=1.1, ls=":")
ax.plot(t[:turn+1], r["a_x"][:turn+1], color=ink)
for run, color, label in [("a", green, "А"), ("b", orange, "Б")]:
    ax.plot(t[turn:], r[run+"_x"][turn:], color=color)
    ax.text(10.1, r[run+"_x"][np.argmin(abs(t-10.1))]+9, label, color=color, weight="bold")
ax.step(t, r["a_last_x"], color=blue, where="post", ls="--", lw=2)
ax.scatter(t[-1], r["a_last_x"][-1], color=blue, s=46, zorder=5)
ax.text(5.5, px-23, "ДПС хранит последнюю точку до нового наблюдения", color=blue, ha="left")
fig.text(.045, .04, "Источник — автономный C++ тест PursuitVisibility.cpp, синтетический квартал.  "
         "Схема по данным Search.csv.  Проверка в UE 5.6 не проводилась.", fontsize=10.5, color=muted)
fig.savefig(base / "Search.png")
