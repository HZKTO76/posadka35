"""№41 «Без авторских». План 2 из DuetReview.h, ведёт Царёв.

Из unreal/ — python3 -B Tests/DuetClip.py <папка рендеров> [папка выдачи]
Вход — frames/0000.jpg…0167.jpg, duet-cuts.csv, duet.s16 и шесть t*.jpg.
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
HEADER = "tick,phase,elapsed,cut,lit,choice,hits,edit,speaker,line".split(",")
# В журнале экспортируется состояние перед вводом на текущем такте.
SEGMENTS = [(0, 1), (384, 2), (457, 3), (841, 4), (1417, 6), (2377, 7), (2833, 8), (3217, 9)]
HITS = (961, 1117, 1273)
BELL_MS = (1000, 2300, 3600)
DETAILS = ((5., "Фойе", "Царёв просит закрыть дверь"),
           (8., "Фойе", "«Бенедикт, верни авансы»"),
           (11., "Фойе", "Утюг оставляет запись у себя"),
           (12., "Без имён", "Друзья читают за клиентов"),
           (15., "Касса", "Чек из киоска и возврат Халифакса"),
           (14.5, "Подложка весов", "Оттиск с номером акта"))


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


def sequence(stream):
    assert stream.fieldnames == HEADER
    rows = list(stream)
    assert len(rows) == TICKS
    segments = []
    for tick, row in enumerate(rows):
        phase = int(row["phase"])
        assert int(row["tick"]) == tick and 181 <= int(row["cut"]) <= 192
        if not segments or phase != segments[-1][1]:
            segments.append((tick, phase))
        dt = tick - segments[-1][0]
        assert abs(float(row["elapsed"]) - dt / HZ) < .001
        assert int(row["choice"]) == (2 if phase >= 3 else 0)
        assert int(row["edit"]) == int(phase >= 8)
        hits = sum(tick >= after for after in HITS)
        assert int(row["hits"]) == hits
        window = phase == 4 and hits < 3 and dt >= BELL_MS[hits]*HZ//1000-24
        assert int(row["lit"]) == int(window)
        if phase == 6:
            who = ("ЦАРЁВ", "ЗАПИСЬ", "УТЮГ", "КАССА")[dt // (2*HZ)]
        else:
            who = {1: "ЦАРЁВ", 2: "", 3: "УТЮГ", 4: "",
                   7: "МАМА" if dt < 384 else "", 8: "ЦАРЁВ", 9: ""}[phase]
        assert None not in row and row["speaker"] == who and row["line"].strip()
    assert segments == SEGMENTS
    for text in {row["line"] for row in rows}:
        assert max(map(BODY.getlength, lines(text))) <= 546
    return rows, {phase: tick for tick, phase in segments}


def check_audio(channels, starts):
    assert len(channels) == SECONDS * 48000 * 2
    assert all(max(map(abs, channels[side::2])) in range(400, 32767) for side in (0, 1))
    assert channels[0::2] != channels[1::2]
    # Три одинаковых скрипа и звона. В миксе №41 музыка идёт только
    # после трёх принятых сигналов. Проверяем до сжатия дорожки в AAC.
    common = None
    for ms, after in zip(BELL_MS, HITS):
        strike = starts[4]*800 + ms*96
        assert after*800 == strike
        sample = channels[strike-409*96:strike+254*96]
        if common is None:
            common = sample
        assert len(sample) == 663*96 and sample == common
        assert max(map(abs, channels[strike:strike+12*96])) > 4000
    # Не выпускать ролик с подписью r02, если приехал тихий вариант
    # без мастера. Саму запись при загрузке сверяет PosadkaMaster.cpp.
    stage = channels[starts[6]*800:starts[7]*800]
    assert len(stage) == 8*48000*2
    assert sum(x*x for x in stage) > len(stage)*1400**2, "Нет полного микса r02"


def sources(root):
    with (root / "duet-cuts.csv").open(encoding="utf-8-sig", newline="") as source:
        cues, starts = sequence(csv.DictReader(source))
    pcm = root / "duet.s16"
    assert pcm.stat().st_size == SECONDS * 48000 * 4
    channels = array.array("h")
    with pcm.open("rb") as source:
        channels.fromfile(source, SECONDS * 48000 * 2)
    if sys.byteorder != "little":
        channels.byteswap()
    check_audio(channels, starts)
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
    hits = int(row["hits"])
    speaker = row["speaker"] or {2: "ВЫБОР", 4: "ПУЛЬТ", 7: "ЗВОНОК", 9: "ИТОГ"}[phase]
    note = {1: "Без авторских    /    ДК в Харовске", 2: "1    Фойе      2    Мешап на сцене",
            3: "Ведёт Царёв", 4: "Сигналы приняты" if hits == 3 else
            f"Сигнал {hits+1} из 3     /     E    " + ("СЕЙЧАС" if row["lit"] == "1" else "В цветной зоне"),
            6: "Мешап Царёва    /    r02.mp3",
            7: "Входящий звонок" if row["speaker"] else "1    Вместе      2    Ответит Утюг",
            8: "Отвечают вдвоём",
            9: "E    Завершить встречу" if elapsed >= .8 else "1    Другой способ"}[phase]
    assert ACTOR.getlength(speaker) + ACTOR.getlength(note) < 533
    d.text((14, 248), speaker, MINT, ACTOR)
    d.text((562, 248), note, AMBER, ACTOR, anchor="ra")
    parts = lines(row["line"])
    for j, part in enumerate(parts):
        d.text((14, (269 if len(parts) > 1 else 278) + j*22), part, PAPER, BODY)
    if phase == 4:
        # Та же шкала и длительность окна, что в PosadkaDuetHud.cpp.
        def column(ms):
            return 14 + round(547 * min(1., ms / 3900))
        d.rectangle((14, 320, 561, 324), "#314350")
        for k, ms in enumerate(BELL_MS):
            color = MINT if k < hits else AMBER if k == hits else DIM
            d.rectangle((column(ms-200), 320, column(ms+300), 324), color)
        x = column(elapsed*1000)
        d.rectangle((x-1, 317, x+1, 327), PAPER)
    footer = "№41   ·   Blender Cycles вне UE   ·   Музыка из r02.mp3   ·   Шумы C++   ·   Без озвучки"
    assert SMALL.getlength(footer) < 548
    d.text((14, 333), footer, DIM, SMALL)
    d.rectangle((0, CANVAS[1]-3, WIDTH*(i+1)//FRAMES, CANVAS[1]-1), MINT)
    return page


def movie(root, cues, target, *, seconds=SECONDS, audio_name="duet.s16", draw=caption):
    frames = seconds * FPS
    assert len(cues) == seconds * HZ
    # Включая стереодорожку и заголовки MP4. При превышении лимита
    # пересобираем из исходных кадров, сохраняя полную длину сцены.
    for quality, cap in ((24, 146), (27, 125), (30, 108)):
        args = ["ffmpeg", "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24",
                "-s", f"{WIDTH}x{CANVAS[1]}", "-r", str(FPS), "-i", "-",
                "-f", "s16le", "-ar", "48000", "-ac", "2", "-i", str(root / audio_name),
                "-c:v", "libx264", "-threads", "3", "-crf", str(quality), "-maxrate", f"{cap}k",
                "-bufsize", "185k", "-preset", "medium", "-pix_fmt", "yuv420p",
                "-c:a", "aac", "-b:a", "64k", "-movflags", "+faststart", str(target)]
        with subprocess.Popen(args, stdin=subprocess.PIPE) as proc:
            for i in range(frames):
                proc.stdin.write(draw(root, i, cues[i*STEP]).tobytes())
            proc.stdin.close()
            if proc.wait():
                raise RuntimeError("ffmpeg")
        if target.stat().st_size < 780_000:
            break
    assert 0 < target.stat().st_size < 780_000
    tracks = json.loads(subprocess.check_output(["ffprobe", "-v", "error", "-of", "json",
        "-show_streams", str(target)]))["streams"]
    video, audio = tracks
    assert video["codec_name"] == "h264" and int(video["nb_frames"]) == frames
    assert audio["codec_name"] == "aac" and audio["channels"] == 2 and audio["sample_rate"] == "48000"
    assert all(abs(float(s["duration"]) - seconds) < .03 for s in tracks)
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
    # Общий вид, пульт, сцена с друзьями, телефон и ответ крупным планом.
    shots = [(1, .83, "У кассы в фойе"), (3, .72, "ДК перед выступлением"),
             (4, 2.36, "Второй сигнал на пульте"), (6, 2.91, "Мешап из обещаний Халифакса"),
             (7, .73, "Звонок Мамы"), (8, 1.1, "Царёв отвечает за двоих")]
    main = []
    for phase, elapsed, label in shots:
        i = round((starts[phase] / HZ + elapsed) * FPS)
        main.append((root / f"frames/{i:04}.jpg", f"00:{i / FPS:04.1f}    /    {label}"))
    sheet("№41    /    Без авторских", main, dest / "Duet.jpg")
    variants = [(root / f"t{time:.2f}.jpg", f"{route}    /    {label}") for time, route, label in DETAILS]
    sheet("№41    /    Ведёт Утюг", variants, dest / "Details.jpg")


if __name__ == "__main__":
    source = Path(sys.argv[1])
    output = Path(sys.argv[2]) if len(sys.argv) == 3 else source
    output.mkdir(parents=True, exist_ok=True)
    rows, cuts = sources(source)
    contacts(source, cuts, output)
    movie(source, rows, output / "Duet.mp4")
