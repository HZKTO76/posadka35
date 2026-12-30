"""№38 «По чеку». Кадры Blender и стереофонические эффекты C++ по журналу 120 Гц.

Из unreal/ — python3 Tests/MarketClip.py <папка с frames/0000.jpg, market-cuts.csv и market.s16>
"""
import array
import csv
import json
from pathlib import Path
import subprocess
import sys

from PIL import Image, ImageDraw, ImageFont

WIDTH, HEIGHT, FPS, HZ = 576, 240, 6, 120
SECONDS, STEP = 32, HZ // FPS
FRAMES, TICKS = SECONDS * FPS, SECONDS * HZ
CANVAS = (WIDTH, HEIGHT + 118)
INK, PAPER, MINT, DIM, AMBER = "#0d191b", "#fff9ec", "#79dfcc", "#aec6c5", "#ffc77c"
HEADER = "tick,phase,elapsed,cut,lit,choice,focus,seen,speaker,line".split(",")
ACTORS = {1: "ЦАРЁВ", 2: "УТЮГ", 3: "", 4: "ЦАРЁВ", 6: "ЦАРЁВ", 7: "",
          9: "", 10: "УТЮГ", 11: "ХОЗЯЙКА", 12: "ЦАРЁВ", 13: "УТЮГ"}
SIGNS = ("", "Рыба", "Птица", "Якорь")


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
    with (root / "market-cuts.csv").open(encoding="utf-8-sig", newline="") as source:
        stream = csv.DictReader(source)
        assert stream.fieldnames == HEADER
        cues = list(stream)
    assert len(cues) == TICKS
    starts = {}
    for tick, row in enumerate(cues):
        phase, focus = int(row["phase"]), int(row["focus"])
        assert int(row["tick"]) == tick and int(row["cut"]) >= 0
        assert row["speaker"] == ACTORS[phase] and row["line"].strip() and None not in row
        assert int(row["choice"]) == (3 if phase >= 7 else 0)
        key = (phase, focus) if phase == 4 else phase
        start = starts.setdefault(key, tick)
        assert abs(float(row["elapsed"]) - (tick - start) / HZ) < .001
        assert int(row["lit"]) == int(phase == 7 and tick - start >= 252)
        if phase >= 6:
            assert int(row["seen"]) == 7
    # Переключения по вводу отражаются в журнале со следующего такта.
    assert list(starts) == [1, 2, 3, (4, 1), (4, 3), (4, 2), 6, 7, 9, 10, 11, 12, 13]
    for key, second in zip(starts, (0, 3.2, 5.9, 7.2, 9.2, 11.2, 13.4, 15.6, 18, 19.2, 22.4, 25.8, 28.6)):
        assert 0 <= starts[key] - round(second * HZ) <= 1, (key, starts[key])
    for text in {row["line"] for row in cues}:
        lines(text)

    pcm = root / "market.s16"
    assert pcm.stat().st_size == SECONDS * 48000 * 4
    channels = array.array("h")
    with pcm.open("rb") as source:
        channels.fromfile(source, SECONDS * 48000 * 2)
    if sys.byteorder != "little":
        channels.byteswap()
    assert all(max(map(abs, channels[side::2])) in range(400, 32767) for side in (0, 1))
    assert channels[0::2] != channels[1::2]
    # Сверяем запись Каспера с живым звоном на вывеске и сигналом домофона.
    for phase in (1, 2, (4, 1), (4, 3), (4, 2), 7, 9, 10, 11, 12):
        begin = starts[phase] * (48000 // HZ) * 2
        assert max(map(abs, channels[begin:begin+96000])) > 240, phase
    signal = (starts[7] + 252) * (48000 // HZ) * 2
    assert max(map(abs, channels[signal:signal+800])) > 1800
    assert max(map(abs, channels[signal-4800:signal])) < 1400
    for phase, delay in ((2, 1680), ((4, 2), 304)):
        begin = starts[phase] * (48000 // HZ) * 2 + delay * 96
        assert max(map(abs, channels[begin:begin+96*95])) > 1500
    mark = starts[12] * 800 + 2051 * 96
    bird = starts[(4, 2)] * 800 + 304 * 96
    assert channels[mark:mark+253*96] == channels[bird:bird+253*96]
    for i in range(FRAMES):
        with Image.open(root / f"frames/{i:04}.jpg") as shot:
            assert shot.size == (WIDTH, HEIGHT) and shot.format == "JPEG", i
            shot.verify()
    return cues, starts


def frame(root, i):
    with Image.open(root / f"frames/{i:04}.jpg") as shot:
        return shot.convert("RGB")


def caption(root, i, row):
    page = Image.new("RGB", CANVAS, INK)
    page.paste(frame(root, i))
    d = ImageDraw.Draw(page)
    phase, elapsed = int(row["phase"]), float(row["elapsed"])
    seen = int(row["seen"]).bit_count()
    speaker = row["speaker"] or {3: "ПОИСК", 7: "ДОМОФОН", 9: "ОТВЕТ"}[phase]
    note = {1: "Утренний рынок", 2: "Запись Каспера",
            3: "1   Слева      2   В центре      3   Справа",
            4: f"{SIGNS[int(row['focus'])]}     /     Осмотрено {seen} из 3",
            6: "3    Предложить джингл за запись звонка",
            7: "E    СЕЙЧАС" if row["lit"] == "1" else "Дождись сигнала",
            9: "Связь установлена", 10: "Переговоры", 11: "Домофон",
            12: "До шести", 13: "E    За фигуркой" if elapsed >= .85 else "1    Переиграть"}[phase]
    if phase in (2, 4) and (phase == 2 or int(row["focus"]) == 2):
        delay = 1.68 if phase == 2 else .304
        if delay <= elapsed < delay + .42:
            note = "Звон на записи" if phase == 2 else "Тот же звон"
    if phase == 12:
        note = "Отбивка на r02" if elapsed < 2 else "Чистый звон"
    assert ACTOR.getlength(speaker) + ACTOR.getlength(note) < 533
    d.text((14, 249), speaker, MINT, ACTOR)
    d.text((562, 249), note, AMBER, ACTOR, anchor="ra")
    parts = lines(row["line"])
    for j, part in enumerate(parts):
        d.text((14, (272 if len(parts) > 1 or phase == 7 else 278) + j*24), part, PAPER, BODY)
    if phase == 7:
        def x(t):
            return 14 + round(547 * min(1, t / 3.5))

        d.rectangle((14, 320, 561, 324), "#354648")
        d.rectangle((x(2.1), 320, 561, 324), MINT)
        d.rectangle((x(elapsed)-1, 317, x(elapsed)+1, 327), AMBER)
    footer = "№38    /    По чеку     ·     Blender Cycles     ·     Вне UE     ·     Звук C++     ·     6 к/с"
    assert SMALL.getlength(footer) < 548
    d.text((14, 333), footer, DIM, SMALL)
    d.rectangle((0, CANVAS[1]-3, WIDTH*(i+1)//FRAMES, CANVAS[1]-1), MINT)
    return page


def movie(root, cues):
    target = root / "Market.mp4"
    # Ограничиваем пиковый поток и размер буфера для короткого ролика.
    for quality, cap in ((26, 171), (28, 146)):
        args = ["ffmpeg", "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24",
                "-s", f"{WIDTH}x{CANVAS[1]}", "-r", str(FPS), "-i", "-",
                "-f", "s16le", "-ar", "48000", "-ac", "2", "-i", str(root / "market.s16"),
                "-c:v", "libx264", "-threads", "3", "-crf", str(quality), "-maxrate", f"{cap}k",
                "-bufsize", "212k", "-preset", "medium", "-pix_fmt", "yuv420p",
                "-c:a", "aac", "-b:a", "56k", "-movflags", "+faststart", str(target)]
        with subprocess.Popen(args, stdin=subprocess.PIPE) as proc:
            for i in range(FRAMES):
                proc.stdin.write(caption(root, i, cues[i*STEP]).tobytes())
            proc.stdin.close()
            if proc.wait():
                raise RuntimeError("ffmpeg")
        if target.stat().st_size < 1_000_000:
            break
    assert 0 < target.stat().st_size < 1_000_000
    tracks = json.loads(subprocess.check_output(["ffprobe", "-v", "error", "-of", "json",
        "-show_streams", str(target)]))["streams"]
    video, audio = tracks
    assert video["codec_name"] == "h264" and int(video["nb_frames"]) == FRAMES
    assert audio["codec_name"] == "aac" and audio["channels"] == 2 and audio["sample_rate"] == "48000"
    assert all(abs(float(s["duration"]) - SECONDS) < .03 for s in tracks)
    print(f"{target.name}   {target.stat().st_size} bytes   CRF {quality}")


def contact(root, starts):
    page = Image.new("RGB", (1168, 904), INK)
    d = ImageDraw.Draw(page)
    d.text((12, 12), "№38    /    По чеку", PAPER, TITLE)
    d.text((1154, 18), "Blender Cycles   ·   Модели и постановка из C++   ·   Вне UE", DIM, ACTOR, anchor="ra")
    shots = [(1, .8, "Рыночные ряды"), (1, 2.1, "Царёв"), (2, 1.1, "Рисунок Каспера"),
             ((4, 2), .9, "Птица над волной"), (7, 1.7, "Домофон"), (10, 1.2, "Утюг")]
    for j, (phase, elapsed, label) in enumerate(shots):
        i = round((starts[phase] / HZ + elapsed) * FPS)
        x, y = 6 + (j % 2) * 580, 54 + (j // 2) * 280
        page.paste(frame(root, i), (x, y))
        d.text((x+6, y+249), f"00:{i / FPS:04.1f}    /    {label}", MINT if j in (2, 3) else PAPER, ACTOR)
    page.save(root / "Market.jpg", quality=82, optimize=True)


def comparison(root):
    rows = (("t2.50.jpg", "За Утюга    /    сперва слушаем"),
            ("t5.10.jpg", "После чая    /    вмятина на термосе"),
            ("t4.50.jpg", "После возврата    /    оба чека"),
            ("t5.20.jpg", "Проверка    /    та же касса"),
            ("t26.40.jpg", "Просьба о копии    /    ранняя печать"),
            (None, "Вызов    /    касание кнопки"))
    page = Image.new("RGB", (1168, 904), INK)
    d = ImageDraw.Draw(page)
    d.text((12, 12), "№38    /    Другие варианты", PAPER, TITLE)
    d.text((1154, 18), "Blender Cycles   ·   Модели и постановка из C++   ·   Вне UE", DIM, ACTOR, anchor="ra")
    for j, (path, label) in enumerate(rows):
        x, y = 6 + (j % 2) * 580, 54 + (j // 2) * 280
        with Image.open(root / (path or "frames/0111.jpg")) as shot:
            assert shot.size == (WIDTH, HEIGHT)
            page.paste(shot, (x, y))
        d.text((x+6, y+249), label, MINT if j in (2, 3) else PAPER, ACTOR)
    page.save(root / "Clues.jpg", quality=82, optimize=True)


if __name__ == "__main__":
    path = Path(sys.argv[1])
    rows, cuts = sources(path)
    contact(path, cuts)
    comparison(path)
    movie(path, rows)
