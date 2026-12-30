"""№39 «Бронза не звенит». Звонок Касперу, план 3 из AppraisalReview.h.

Из unreal/ — python3 -B Tests/AppraisalClip.py <папка рендеров> [папка выдачи]
Вход — frames/0000.jpg…0167.jpg, appraisal-cuts.csv, appraisal.s16 и шесть t*.jpg.
"""
import array
import csv
import json
from pathlib import Path
import subprocess
import sys

from PIL import Image, ImageDraw, ImageFont

WIDTH, HEIGHT, FPS, HZ = 576, 240, 6, 120
SECONDS, STEP = 28, HZ // FPS
FRAMES, TICKS = SECONDS * FPS, SECONDS * HZ
CANVAS = (WIDTH, HEIGHT + 118)
INK, PAPER, MINT, DIM, AMBER = "#0b1720", "#fffaf1", "#80e5c5", "#afc1ce", "#ffc672"
HEADER = "tick,phase,elapsed,cut,lit,choice,step,offer,speaker,line".split(",")
ACTORS = {1: "ЦАРЁВ", 2: "", 3: "", 5: "", 6: "ЦАРЁВ", 7: "ХОЗЯЙКА", 8: "УТЮГ",
          9: "", 10: "ЦАРЁВ", 11: "КАСПЕР", 12: "УТЮГ", 13: ""}
# Первые такты при нажатиях E, 1 и 3 соответственно на 864, 984 и 2028.
STARTS = (0, 384, 576, 865, 985, 1273, 1681, 1873, 2029, 2389, 2797, 3109)
DETAILS = ((2., "После джингла", "Царёв принёс птицу"),
           (6.6, "Без таймера", "Утюг придерживает лоток"),
           (13.2, "После джингла", "Обвинение хозяйки"),
           (18.1, "Без оттиска", "Царёв решает уйти"),
           (21.9, "Без оттиска", "Утюг вспоминает Рому"),
           (23.3, "Без оттиска", "Цена за адрес оценщика"))


def face(size, bold=False):
    return ImageFont.truetype("DejaVuSans" + ("-Bold" if bold else "") + ".ttf", size)


BODY, SMALL, ACTOR, TITLE = face(19), face(12), face(14, True), face(20, True)


def lines(text):
    if BODY.getlength(text) <= 546:
        return [text]
    words = text.split()
    options = [(" ".join(words[:k]), " ".join(words[k:])) for k in range(1, len(words))]
    pair = min(options, key=lambda p: max(map(BODY.getlength, p)))
    assert max(map(BODY.getlength, pair)) <= 546, text
    return pair


def sources(root):
    with (root / "appraisal-cuts.csv").open(encoding="utf-8-sig", newline="") as source:
        stream = csv.DictReader(source)
        assert stream.fieldnames == HEADER
        cues = list(stream)
    assert len(cues) == TICKS
    starts = {}
    for tick, row in enumerate(cues):
        phase = int(row["phase"])
        assert int(row["tick"]) == tick and 144 <= int(row["cut"]) <= 162
        assert row["speaker"] == ACTORS[phase] and row["line"].strip() and None not in row
        assert int(row["offer"]) == 1 and int(row["choice"]) == (3 if phase >= 10 else 0)
        assert int(row["step"]) == (2 if phase >= 7 else 1 if phase >= 5 else 0)
        start = starts.setdefault(phase, tick)
        assert abs(float(row["elapsed"]) - (tick - start) / HZ) < .001
        assert int(row["lit"]) == int(phase == 3 and tick - start >= HZ * 2)
    assert list(starts) == list(ACTORS) and tuple(starts.values()) == STARTS
    for text in {row["line"] for row in cues}:
        lines(text)

    pcm = root / "appraisal.s16"
    assert pcm.stat().st_size == SECONDS * 48000 * 4
    channels = array.array("h")
    with pcm.open("rb") as source:
        channels.fromfile(source, SECONDS * 48000 * 2)
    if sys.byteorder != "little":
        channels.byteswap()
    assert all(max(map(abs, channels[side::2])) in range(400, 32767) for side in (0, 1))
    assert channels[0::2] != channels[1::2]
    for phase in (1, 2, 3, 6, 7, 8, 10, 11, 12):
        begin = starts[phase] * (48000 // HZ) * 2
        assert max(map(abs, channels[begin:begin+96000])) > 240, phase
    # Сверяем монтаж и исходные отсчёты контактов с чашей и двойного щелчка.
    for phase, delay in ((2, 950), (3, 2000), (3, 2117), (8, 480)):
        begin = starts[phase] * (48000 // HZ) * 2 + delay * 96
        for ch in (0, 1):
            assert not any(channels[begin-20*96+ch:begin:2])
            assert max(map(abs, channels[begin+ch:begin+8*96:2])) > 2400
    return cues, starts


def shot(path):
    with Image.open(path) as image:
        assert image.size == (WIDTH, HEIGHT) and image.format == "JPEG", path
        return image.convert("RGB")


def caption(root, i, row):
    page = Image.new("RGB", CANVAS, INK)
    page.paste(shot(root / f"frames/{i:04}.jpg"))
    d = ImageDraw.Draw(page)
    phase, elapsed = int(row["phase"]), float(row["elapsed"])
    speaker = row["speaker"] or ("ВЕСЫ" if phase <= 5 else "ЛАВКА")
    note = {1: "Бронза не звенит", 2: "Антикварная лавка",
            3: "E    СЕЙЧАС" if row["lit"] == "1" else "E    В цветной зоне",
            5: "1   Снять оттиск     2   Оставить как есть",
            6: "Номер акта", 7: "Оттиск у Царёва", 8: "Забрать зимородка",
            9: "1   Дослушать     2   Уйти     3   Позвонить Касперу",
            10: "Звонок Касперу", 11: "Громкая связь", 12: "У прилавка",
            13: "E    Завершить встречу" if elapsed >= .85 else "1    Другой ответ"}[phase]
    assert ACTOR.getlength(speaker) + ACTOR.getlength(note) < 533
    d.text((14, 249), speaker, MINT, ACTOR)
    d.text((562, 249), note, AMBER, ACTOR, anchor="ra")
    parts = lines(row["line"])
    for j, part in enumerate(parts):
        d.text((14, (272 if len(parts) > 1 or phase == 3 else 278) + j*24), part, PAPER, BODY)
    if phase == 3:
        def x(t):
            return 14 + round(547 * min(1, t / 3.2))

        d.rectangle((14, 320, 561, 324), "#314350")
        d.rectangle((x(2.), 320, 561, 324), AMBER)
        d.rectangle((x(elapsed)-1, 317, x(elapsed)+1, 327), PAPER)
    footer = "№39   ·   Blender Cycles вне UE   ·   Авторские шумы C++   ·   Без озвучки   ·   6 к/с"
    assert SMALL.getlength(footer) < 548
    d.text((14, 333), footer, DIM, SMALL)
    d.rectangle((0, CANVAS[1]-3, WIDTH*(i+1)//FRAMES, CANVAS[1]-1), MINT)
    return page


def movie(root, cues, target):
    # Включая стереодорожку и заголовки MP4. При превышении лимита
    # пересобираем из исходных кадров, сохраняя все 28 секунд.
    for quality, cap in ((25, 149), (28, 127)):
        args = ["ffmpeg", "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24",
                "-s", f"{WIDTH}x{CANVAS[1]}", "-r", str(FPS), "-i", "-",
                "-f", "s16le", "-ar", "48000", "-ac", "2", "-i", str(root / "appraisal.s16"),
                "-c:v", "libx264", "-threads", "3", "-crf", str(quality), "-maxrate", f"{cap}k",
                "-bufsize", "185k", "-preset", "medium", "-pix_fmt", "yuv420p",
                "-c:a", "aac", "-b:a", "56k", "-movflags", "+faststart", str(target)]
        with subprocess.Popen(args, stdin=subprocess.PIPE) as proc:
            for i in range(FRAMES):
                proc.stdin.write(caption(root, i, cues[i*STEP]).tobytes())
            proc.stdin.close()
            if proc.wait():
                raise RuntimeError("ffmpeg")
        if target.stat().st_size < 750_000:
            break
    assert 0 < target.stat().st_size < 750_000
    tracks = json.loads(subprocess.check_output(["ffprobe", "-v", "error", "-of", "json",
        "-show_streams", str(target)]))["streams"]
    video, audio = tracks
    assert video["codec_name"] == "h264" and int(video["nb_frames"]) == FRAMES
    assert audio["codec_name"] == "aac" and audio["channels"] == 2 and audio["sample_rate"] == "48000"
    assert all(abs(float(s["duration"]) - SECONDS) < .03 for s in tracks)
    print(f"{target.name}   {target.stat().st_size} bytes   CRF {quality}")


def sheet(title, views, target):
    page = Image.new("RGB", (1168, 904), INK)
    d = ImageDraw.Draw(page)
    d.text((12, 12), title, PAPER, TITLE)
    d.text((1154, 18), "Blender Cycles   ·   Модели и постановка из C++   ·   Вне UE", DIM, ACTOR, anchor="ra")
    for j, (path, label) in enumerate(views):
        x, y = 6 + (j % 2) * 580, 54 + (j // 2) * 280
        page.paste(shot(path), (x, y))
        assert ACTOR.getlength(label) < WIDTH - 16
        d.text((x+6, y+249), label, MINT if j in (2, 3) else PAPER, ACTOR)
    page.save(target, quality=82, optimize=True)


def contacts(root, starts, dest):
    shots = [(1, .85, "В антикварной лавке"), (2, .78, "Царёв ставит птицу на весы"),
             (6, 1.64, "Оттиск номера"), (8, .92, "Утюг забирает зимородка"),
             (10, .8, "Звонок Касперу"), (12, 1.06, "У прилавка")]
    main = []
    for phase, elapsed, label in shots:
        i = round((starts[phase] / HZ + elapsed) * FPS)
        main.append((root / f"frames/{i:04}.jpg", f"00:{i / FPS:04.1f}    /    {label}"))
    sheet("№39    /    Бронза не звенит", main, dest / "Appraisal.jpg")
    variants = [(root / f"t{time:.2f}.jpg", f"{route}    /    {label}") for time, route, label in DETAILS]
    sheet("№39    /    Другие варианты", variants, dest / "Details.jpg")


if __name__ == "__main__":
    source = Path(sys.argv[1])
    output = Path(sys.argv[2]) if len(sys.argv) == 3 else source
    output.mkdir(parents=True, exist_ok=True)
    rows, cuts = sources(source)
    contacts(source, cuts, output)
    movie(source, rows, output / "Appraisal.mp4")
