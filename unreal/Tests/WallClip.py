"""№43 «За стенкой». Сначала запись Утюга, другу отдают копию без Дюши."""
from pathlib import Path
from PIL import Image, ImageDraw
import array
import csv
import sys

from DuetClip import (
    WIDTH, HZ, STEP, FPS, CANVAS, AMBER, MINT, DIM, INK, PAPER, ACTOR, BODY, SMALL,
    shot, lines, movie, sheet,
)

SECONDS = 40
FRAMES = FPS * SECONDS
SEGMENTS = [(0, 1), (480, 2), (600, 3), (1200, 2), (1260, 3), (1860, 2),
            (1920, 3), (2520, 5), (3480, 6), (3600, 7), (4080, 8), (4464, 10)]


def sources(folder):
    with (folder / "wall-cuts.csv").open(encoding="utf-8", newline="") as file:
        rows = list(csv.DictReader(file))
    assert len(rows) == SECONDS * HZ
    segments = []
    for i, row in enumerate(rows):
        assert None not in row and int(row["tick"]) == i
        phase = int(row["phase"])
        if not segments or segments[-1][1] != phase:
            segments.append((i, phase))
        assert abs(float(row["elapsed"]) - (i-segments[-1][0])/HZ) < .0001
        assert 204 <= int(row["cut"]) <= 213
        assert int(row["choice"]) == 2*(i >= 3600)
        assert int(row["mask"]) == 2*(i >= 1200) + (i >= 1860) + 4*(i >= 2520)
        assert int(row["hit"]) == int(853 <= i < 1200 or 1513 <= i < 1860 or 2293 <= i < 2520)
        assert int(row["lit"]) == int(828 <= i <= 852 or 1488 <= i <= 1512 or 2268 <= i <= 2292)
        assert row["line"] and bool(row["speaker"]) == (phase in (1, 5, 7, 8))
        assert max(map(BODY.getlength, lines(row["line"]))) <= 546
    assert segments == SEGMENTS
    samples = array.array("h")
    with (folder / "wall.s16").open("rb") as stream:
        samples.frombytes(stream.read())
    assert len(samples) == SECONDS*96000

    def block(t, length):
        return samples[t*96:(t+length)*96]
    # Две записи и третий канал с плавным суммированием в противофазе.
    assert block(10500, 2930) == block(16000, 2930)
    assert max(map(abs, block(19100, 220))) < max(map(abs, block(13600, 220))) / 5
    assert block(19340, 1380) == block(22340, 1380)
    assert block(19340, 560) == block(30740, 560)
    assert block(20220, 170) != block(31620, 170)
    return rows


def caption(root, i, row):
    page = Image.new("RGB", CANVAS, INK)
    page.paste(shot(root / f"frames/{i:04}.jpg"))
    d = ImageDraw.Draw(page)
    phase, elapsed = int(row["phase"]), float(row["elapsed"])
    name = row["speaker"] or {2: "КАНАЛЫ", 3: "ЗАПИСЬ", 6: "ВЫБОР", 10: "ИТОГ"}[phase]
    mask = int(row["mask"])
    channel = {0: "Труба", 2: "Стена", 3: "Сведение"}.get(mask)
    key = "Принято" if row["hit"] == "1" else "E    Сейчас" if row["lit"] == "1" else "E    В жёлтой зоне"
    note = {1: "За стенкой    /    Шиномонтаж", 2: "1    Стена      2    Труба" + ("      3    Свести" if mask == 3 else ""),
            3: f"{channel}    /    {key}", 5: "Запись у бокса" if elapsed < 4 else "Знакомый голос",
            6: "1    Весь дубль      2    Угроза      3    Переслушать",
            7: "Копия без Дюши", 8: "К воротам",
            10: "2    Копия      E    Завершить монтаж" if elapsed >= .8 else "1    Передумать      2    Копия"}[phase]
    assert ACTOR.getlength(name) + ACTOR.getlength(note) < 535
    d.text((14, 248), name, MINT, ACTOR)
    d.text((562, 248), note, AMBER, ACTOR, anchor="ra")
    parts = lines(row["line"])
    for j, part in enumerate(parts):
        d.text((14, (269 if len(parts)>1 else 278)+22*j), part, PAPER, BODY)
    if phase == 3:
        at = 3.1 if mask == 3 else 2.1

        def column(t):
            return 14 + round(547 * min(1., t/5.))
        d.rectangle((14, 320, 561, 324), "#314350")
        d.rectangle((column(at-.2), 320, column(at+.3), 324), MINT if row["hit"] == "1" else AMBER)
        x = column(at if row["hit"] == "1" else elapsed)
        d.rectangle((x-1, 317, x+1, 327), PAPER)
    footer = "№43   ·   Blender Cycles вне UE   ·   Камеры и звук из C++   ·   Без озвучки"
    d.text((14, 333), footer, DIM, SMALL)
    d.rectangle((0, CANVAS[1]-3, WIDTH*(i+1)//FRAMES, CANVAS[1]-1), MINT)
    return page


def contacts(root, output):
    times = [(1., "У бокса Мамы"), (5.67, "Когда стихает компрессор"),
             (8.5, "Стена и труба"), (19.5, "Царёв сводит каналы"),
             (26., "«Второй — Дюша»"), (32.83, "«Оставь паузу»")]
    sheet("№43   /   За стенкой", [
        (root / f"frames/{round(t*FPS):04}.jpg", f"{t:.2f} с    /    {text}") for t, text in times
    ], output / "Wall.jpg")
    if (root / "v1-t1.00.jpg").exists():
        views = []
        for t, label in [("1.00", "Свет в мастерской"), ("5.60", "Показания манометра"),
                         ("8.60", "Название каждого канала")]:
            views.append((root / f"v1-t{t}.jpg", f"Первый проход    /    {label}"))
            views.append((root / f"t{t}.jpg", f"После правки    /    {label}"))
        sheet("№43   /   Свет и крупные планы", views, output / "Meters.jpg")


if __name__ == "__main__":
    source = Path(sys.argv[1])
    dest = Path(sys.argv[2]) if len(sys.argv)>2 else source
    dest.mkdir(exist_ok=True, parents=True)
    cues = sources(source)
    contacts(source, dest)
    movie(source, cues, dest / "Wall.mp4", seconds=SECONDS, audio_name="wall.s16", draw=caption)
