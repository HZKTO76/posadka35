"""Графики автономного теста. Из unreal/ запустить python Docs/SpikePlot.py."""
import csv
from collections import defaultdict
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.ticker import FuncFormatter


ROOT = Path(__file__).resolve().parent
runs = defaultdict(lambda: defaultdict(list))
with (ROOT / "SpikeRuns.csv").open(encoding="utf-8", newline="") as source:
    for row in csv.DictReader(source):
        if int(row["fps"]) != 120:
            continue
        values = runs[row.pop("trial"), int(row.pop("wet"))]
        for key, value in row.items():
            values[key].append(float(value))

ink, muted, line = "#1A2A41", "#53677C", "#DBE3EC"
teal, blue, orange, red = "#007B73", "#345DBE", "#C7660A", "#B12055"
plt.rcParams.update({"font.size": 11, "text.color": ink, "axes.edgecolor": line,
                     "xtick.color": muted, "ytick.color": muted,
                     "axes.spines.top": False, "axes.spines.right": False,
                     "axes.spines.left": False, "lines.linewidth": 2.5})
fig, axes = plt.subplots(2, 2, figsize=(14, 9), dpi=112)
fig.subplots_adjust(left=.075, right=.958, bottom=.16, top=.782, wspace=.18, hspace=.59)
fig.text(.045, .934, "ВАЗ-2114  /  Наезд на ленту ДПС", fontsize=24, weight="bold")
fig.text(.045, .888, "Скорость на старте 138 км/ч    •    Пятая передача    •    Ровная дорога    •    Время от старта в секундах", color=muted, fontsize=13)

def panel(ax, title, ticks_x, ticks_y):
    ax.set_title(title, loc="left", weight="bold", color=ink, fontsize=15, pad=16)
    ax.grid(axis="y", color=line, linewidth=.8)
    ax.tick_params(length=0, pad=8)
    ax.set_xticks(ticks_x)
    ax.set_yticks(ticks_y)
    ax.xaxis.set_major_formatter(FuncFormatter(lambda x, _: f"{x:g}".replace(".", ",")))

def legend(ax):
    ax.legend(ncol=2, frameon=False, loc="upper right", bbox_to_anchor=(1., 1.01),
              borderaxespad=.1, handlelength=1.6, columnspacing=1.15, handletextpad=.5, fontsize=10.5)

for wet, ax in enumerate(axes[0]):
    panel(ax, ("Сухо" if not wet else "Мокро") + "   /   Скорость, км/ч",
          [0, 2, 4, 6, 8, 9.5], [0, 30, 60, 90, 120, 150])
    ax.set(xlim=(0, 9.5), ylim=(-4, 157))
    for trial, label, color in [("bypass", "Объезд", teal), ("partial", "Накат", blue),
                                ("brake", "Торможение", orange), ("turn", "Поворот", red)]:
        d = runs[trial, wet]
        ax.plot(d["s"], d["kmh"], color=color, label=label)
    first = next(t for t, mask in zip(d["s"], d["mask"]) if mask)
    ax.axvline(first, color=muted, linestyle=":", linewidth=1.3)
    ax.text(first + .13, 11, "Прокол", color=muted, fontsize=10)
    legend(ax)

ax = axes[1, 0]
panel(ax, "Давление, % от номинала", [2.4, 2.7, 3, 3.3, 3.6, 3.9], [0, 25, 50, 75, 100])
ax.set(xlim=(2.4, 3.9), ylim=(-3, 128))
d = runs["partial", 0]
for wheel, label, color in [("fl", "Левые", teal), ("fr", "Правая передняя", red),
                            ("rr", "Правая задняя", blue)]:
    ax.plot(d["s"], [100 * v for v in d[wheel]], color=color, label=label)
ax.legend(ncol=3, loc="upper left", borderaxespad=0., frameon=False, handlelength=1.45,
          columnspacing=1.1, handletextpad=.45, fontsize=10.5)
ax.text(3.12, 64, "Проколы правых шин", color=ink, fontsize=11)
events = [t for i, t in enumerate(d["s"]) if d["mask"][i] != d["mask"][max(0, i - 1)]]
delay = 1000 * (events[1] - events[0])
ax.text(3.12, 52, f"с интервалом {delay:.1f} мс".replace(".", ","), color=muted, fontsize=11)

ax = axes[1, 1]
panel(ax, "Угол опрокидывания при повороте, °", [3, 3.5, 4, 4.5, 5, 5.5, 6], [0, 45, 90, 135, 180])
ax.set(xlim=(3, 6), ylim=(-5, 200))
for wet, label, color in [(0, "Сухо", orange), (1, "Мокро", blue)]:
    d = runs["turn", wet]
    ax.plot(d["s"], d["roll_deg"], color=color, label=label, zorder=3-wet)
    for t, angle, impulse in zip(d["s"], d["roll_deg"], d["impact"]):
        if impulse:
            ax.scatter(t, angle, color=color, edgecolors="white", linewidths=1.3, s=80, zorder=4)
ax.legend(ncol=2, loc="upper left", frameon=False, columnspacing=1.2)
ax.text(3.05, 124, "Точки отмечают удары", color=muted)
ax.text(3.05, 109, "бортом и крышей", color=muted)

fig.text(.045, .066, "Источник   /   Автономная симуляция C++   •   Tests/SpikeScenarios.cpp   •   Docs/SpikeRuns.csv",
         color=ink, weight="bold", fontsize=11.5)
fig.text(.045, .032, "Физика и контакт 120 Гц. Телеметрия каждые 0,1 с и в моменты событий. Unreal Engine не запускался.",
         color=muted, fontsize=11)
fig.savefig(ROOT / "SpikeRuns.png")
