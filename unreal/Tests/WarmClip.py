"""№37. Кадры Blender и стереодорожка C++ по общему журналу на 120 Гц.

python3 Tests/WarmClip.py <папка с frames/0000.jpg, warm-cuts.csv и warm.s16>
"""
import array
import csv
import json
from pathlib import Path
import subprocess
import sys

from PIL import Image, ImageDraw, ImageFont

WIDTH, HEIGHT, FPS, HZ = 576, 240, 6, 120
FRAMES, STEP, TICKS = 24 * FPS, HZ // FPS, 24 * HZ
CANVAS = (WIDTH, HEIGHT + 118)
INK, PAPER, MINT, DIM, AMBER = "#0d191b", "#fff9ec", "#79dfcc", "#aec6c5", "#ffc77c"
HEADER = "tick,phase,elapsed,cut,lit,choice,speaker,line".split(",")
CHOICES = {1: "Чай с Каспером", 2: "Отмена заказа", 3: "Место в команде"}
ACTORS = {1: "ЦАРЁВ", 2: "КАСПЕР", 3: "ЦАРЁВ", 4: "",
          6: "КАСПЕР", 7: "КАСПЕР", 8: "УТЮГ", 9: "ЦАРЁВ"}
BANDS = {1: [(1.8, 3.6)], 2: [(.8, 1.6)], 3: [(.75, 1.25), (2.25, 2.75)]}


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
    with (root / "warm-cuts.csv").open(encoding="utf-8-sig", newline="") as source:
        stream = csv.DictReader(source)
        assert stream.fieldnames == HEADER
        cues = list(stream)
    assert len(cues) == TICKS
    plan = int(cues[-1]["choice"])
    assert plan in CHOICES
    starts = {}
    for tick, row in enumerate(cues):
        # У старого экспортёра запятые в последнем поле не экранированы.
        if None in row:
            row["line"] = ",".join([row["line"], *row.pop(None)])
        phase = int(row["phase"])
        assert int(row["tick"]) == tick and row["lit"] in ("0", "1")
        assert row["speaker"] == ACTORS[phase] and row["line"].strip()
        assert int(row["choice"]) == (plan if phase >= 4 else 0)
        assert int(row["cut"]) >= 0
        start = starts.setdefault(phase, tick)
        assert abs(float(row["elapsed"]) - (tick - start) / HZ) < .001
    assert list(starts) == list(ACTORS)
    assert list(starts.values())[:4] == [0, 384, 792, 1081]
    assert starts[7] - starts[6] == starts[8] - starts[7] == 384
    assert starts[9] - starts[8] == 360
    assert sum(row["lit"] == "1" and (not i or cues[i-1]["lit"] == "0")
               for i, row in enumerate(cues)) == len(BANDS[plan])
    for line in {row["line"] for row in cues}:
        lines(line)

    pcm = root / "warm.s16"
    assert pcm.stat().st_size == 24 * 48000 * 4
    channels = array.array("h")
    with pcm.open("rb") as source:
        channels.fromfile(source, 24 * 48000 * 2)
    if sys.byteorder != "little":
        channels.byteswap()
    assert all(max(map(abs, channels[side::2])) in range(400, 32767) for side in (0, 1))
    assert channels[0::2] != channels[1::2]
    # На входе должен быть дубль спектакля с синхронным фоли, включая рисунок ручкой.
    for phase in (1, 4, 6, 7, 8):
        begin = starts[phase] * (48000 // HZ) * 2
        assert max(map(abs, channels[begin:begin+96000])) > 240, phase
    for i in range(FRAMES):
        with Image.open(root / f"frames/{i:04}.jpg") as shot:
            assert shot.size == (WIDTH, HEIGHT) and shot.format == "JPEG", i
            shot.verify()
    return cues, starts, plan


def frame(root, i):
    with Image.open(root / f"frames/{i:04}.jpg") as shot:
        return shot.convert("RGB")


def caption(root, i, row, plan):
    page = Image.new("RGB", CANVAS, INK)
    page.paste(frame(root, i))
    d = ImageDraw.Draw(page)
    phase, elapsed = int(row["phase"]), float(row["elapsed"])
    speaker = row["speaker"] or CHOICES[plan].upper()
    note = {1: "Киоск у вокзала", 2: "Харовск", 3: "1   Чай      2   Отменить      3   В команду",
            4: "E    СЕЙЧАС" if row["lit"] == "1" else "Жди сигнала",
            6: CHOICES[plan], 7: "Рисунок на чеке", 8: "Завтра на рынке",
            9: "E    В журнал" if elapsed >= .85 else "1    Переиграть"}[phase]
    if phase == 3 and plan == 2:
        note = "1   Чай      2   Отменить"
    assert ACTOR.getlength(speaker) + ACTOR.getlength(note) < 533
    d.text((14, 249), speaker, MINT, ACTOR)
    d.text((562, 249), note, AMBER, ACTOR, anchor="ra")
    parts = lines(row["line"])
    for j, part in enumerate(parts):
        d.text((14, (272 if len(parts) > 1 or phase == 4 else 278) + j*24), part, PAPER, BODY)
    if phase == 4:
        windows = BANDS[plan]
        end = windows[-1][1]

        def x(t):
            return 14 + round(547 * min(1, t/end))

        d.rectangle((14, 320, 561, 324), "#354648")
        for left, right in windows:
            d.rectangle((x(left), 320, x(right), 324), MINT if elapsed < right else DIM)
        d.rectangle((x(elapsed)-1, 317, x(elapsed)+1, 327), AMBER)
    footer = "№37    /    Пока тёплая     ·     Blender Cycles     ·     Вне UE     ·     Звук C++     ·     6 к/с"
    assert SMALL.getlength(footer) < 548
    d.text((14, 333), footer, DIM, SMALL)
    d.rectangle((0, CANVAS[1]-3, WIDTH*(i+1)//FRAMES, CANVAS[1]-1), MINT)
    return page


def movie(root, cues, plan):
    target = root / "Warm.mp4"
    # Ограничиваем пиковый битрейт, чтобы шум в ночных планах
    # не расходовал весь объём на первые секунды.
    for quality, cap in ((26, 244), (28, 216)):
        args = ["ffmpeg", "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24",
                "-s", f"{WIDTH}x{CANVAS[1]}", "-r", str(FPS), "-i", "-",
                "-f", "s16le", "-ar", "48000", "-ac", "2", "-i", str(root / "warm.s16"),
                "-c:v", "libx264", "-threads", "3", "-crf", str(quality), "-maxrate", f"{cap}k",
                "-bufsize", "320k", "-preset", "medium", "-pix_fmt", "yuv420p",
                "-c:a", "aac", "-b:a", "64k", "-movflags", "+faststart", str(target)]
        with subprocess.Popen(args, stdin=subprocess.PIPE) as proc:
            for i in range(FRAMES):
                proc.stdin.write(caption(root, i, cues[i*STEP], plan).tobytes())
            proc.stdin.close()
            if proc.wait():
                raise RuntimeError("ffmpeg")
        if target.stat().st_size <= 1_000_000:
            break
    assert 0 < target.stat().st_size <= 1_000_000
    tracks = json.loads(subprocess.check_output(["ffprobe", "-v", "error", "-of", "json",
        "-show_streams", str(target)]))["streams"]
    video, audio = tracks
    assert video["codec_name"] == "h264" and int(video["nb_frames"]) == FRAMES
    assert audio["codec_name"] == "aac" and audio["channels"] == 2 and audio["sample_rate"] == "48000"
    assert all(abs(float(s["duration"]) - 24.) < .03 for s in tracks)
    print(f"{target.name}   {target.stat().st_size} bytes   CRF {quality}")


def contact(root, starts, plan):
    page = Image.new("RGB", (1168, 904), INK)
    d = ImageDraw.Draw(page)
    d.text((12, 12), "№37    /    Пока тёплая", PAPER, TITLE)
    d.text((1154, 18), "Blender Cycles   ·   Модели и постановка из C++   ·   Вне UE", DIM, ACTOR, anchor="ra")
    shots = [(1, .9, "У вокзала"), (2, .9, "Долг Каспера"), (4, .9, CHOICES[plan]),
             (6, .9, "Ответ Каспера"), (8, .75, "Рисунок на чеке"), (8, 2.1, "Предложение Утюга")]
    for j, (phase, elapsed, label) in enumerate(shots):
        i = round((starts[phase] / HZ + elapsed) * FPS)
        x, y = 6 + (j % 2) * 580, 54 + (j // 2) * 280
        page.paste(frame(root, i), (x, y))
        d.text((x+6, y+249), f"00:{i / FPS:04.1f}    /    {label}", MINT if j in (2, 4) else PAPER, ACTOR)
    page.save(root / "Warm.jpg", quality=82, optimize=True)


if __name__ == "__main__":
    path = Path(sys.argv[1])
    rows, cuts, choice = sources(path)
    contact(path, cuts, choice)
    movie(path, rows, choice)
