"""№44. Сигнал Утюга зовёт на помощь Царёва. Сборка по тактам C++."""
from pathlib import Path
from PIL import Image, ImageDraw
import array
import csv
import sys

from DuetClip import (
    WIDTH, HZ, STEP, FPS, CANVAS, AMBER, MINT, DIM, INK, PAPER, ACTOR, BODY, SMALL,
    shot, lines, movie, sheet,
)

SECONDS = 28
SEGMENTS = [(0, 1), (720, 2), (960, 5), (1140, 6), (1201, 8), (1285, 9),
            (2005, 10), (2485, 11), (2965, 12)]


def sources(folder):
    with (folder / "latch-cuts.csv").open(encoding="utf-8", newline="") as file:
        rows = list(csv.DictReader(file))
    assert len(rows) == SECONDS * HZ
    phases = []
    last = 80.
    for i, row in enumerate(rows):
        assert None not in row and int(row["tick"]) == i
        phase = int(row["phase"])
        if not phases or phases[-1][1] != phase:
            phases.append((i, phase))
        assert abs(float(row["elapsed"]) - (i-phases[-1][0])/HZ) < .0001
        assert 214 <= int(row["cut"]) <= 222
        assert int(row["choice"]) == int(i >= 960)
        assert int(row["called"]) == int(i >= 1201)
        assert int(row["lit"]) == int(1176 <= i < 1201)
        assert row["line"] and bool(row["speaker"]) == (phase in (1, 9, 10, 11))
        assert max(map(BODY.getlength, lines(row["line"]))) <= 546
        x = float(row["tray_x"])
        assert 44 <= x <= last and last - x < .42
        if i <= 2077:
            assert x == 80.
        elif i >= 2221:
            assert x == 44.
        last = x
    assert phases == SEGMENTS
    samples = array.array("h")
    with (folder / "latch.s16").open("rb") as stream:
        samples.frombytes(stream.read())
    assert len(samples) == SECONDS * 96000

    def block(tick, ticks):
        return samples[tick*800:(tick+ticks)*800]

    # Две одинаковых атаки со смещением 61 такт, затем стопор лотка.
    assert block(1140, 35) == block(1201, 35)
    assert max(map(abs, block(1140, 18))) < 2000 < max(map(abs, block(1158, 3)))
    assert max(map(abs, block(2221, 3))) > 3500
    return rows


def caption(root, i, row):
    page = Image.new("RGB", CANVAS, INK)
    page.paste(shot(root / f"frames/{i:04}.jpg"))
    d = ImageDraw.Draw(page)
    phase, elapsed = int(row["phase"]), float(row["elapsed"])
    name = row["speaker"] or {2: "РЕШЕНИЕ", 5: "СИГНАЛ", 6: "СИГНАЛ", 8: "СИГНАЛ", 12: "ИТОГ"}[phase]
    note = {1: "Чужие ключи    /    Мастерская Мамы", 2: "1   Соседи      2   Драка      E   Дубль",
            5: "E    Первый стук", 6: "E    Сейчас" if row["lit"] == "1" else "E    В жёлтой зоне",
            8: "Сигнал принят", 9: "Во дворе", 10: "Выдача ключей", 11: "Два коротких",
            12: "E    Забрать связку" if elapsed >= .8 else "1    Передумать"}[phase]
    assert ACTOR.getlength(name) + ACTOR.getlength(note) < 535
    d.text((14, 248), name, MINT, ACTOR)
    d.text((562, 248), note, AMBER, ACTOR, anchor="ra")
    parts = lines(row["line"])
    for j, part in enumerate(parts):
        d.text((14, (269 if len(parts)>1 else 278)+22*j), part, PAPER, BODY)
    if phase == 6:
        d.rectangle((14, 320, 561, 324), "#314350")
        d.rectangle((14+round(547*.3/.7), 320, 561, 324), AMBER)
        x = 14+round(547*elapsed/.7)
        d.rectangle((x-1, 317, x+1, 327), PAPER)
    footer = "№44   ·   Blender Cycles вне UE   ·   Камеры и звук из C++   ·   Без озвучки"
    d.text((14, 333), footer, DIM, SMALL)
    d.rectangle((0, CANVAS[1]-3, WIDTH*(i+1)//(SECONDS*FPS), CANVAS[1]-1), MINT)
    return page


def contacts(root, output):
    times = [(1., "Окно выдачи"), (7., "Утюг решает"), (9.667, "Первый удар"),
             (11.5, "Царёв зовёт соседей"), (18., "Движение лотка"), (19.33, "Мамин почерк")]
    sheet("№44   /   Чужие ключи", [
        (root / f"frames/{round(t*FPS):04}.jpg", f"{t:.2f} с    /    {text}") for t, text in times
    ], output / "Latch.jpg")
    if (root / "v1-t3.00.jpg").exists():
        views = []
        for t, label in [("3.00", "Свет у окна"), ("7.00", "Рука перед сигналом"),
                         ("9.67", "Касание пластины")]:
            views.append((root / f"v1-t{t}.jpg", f"Первый проход    /    {label}"))
            views.append((root / f"t{t}.jpg", f"После правки    /    {label}"))
        sheet("№44   /   Одинаковые камеры", views, output / "Knock.jpg")


if __name__ == "__main__":
    source = Path(sys.argv[1])
    dest = Path(sys.argv[2]) if len(sys.argv)>2 else source
    dest.mkdir(exist_ok=True, parents=True)
    cues = sources(source)
    contacts(source, dest)
    movie(source, cues, dest / "Latch.mp4", seconds=SECONDS, audio_name="latch.s16", draw=caption)
