"""№40 «Эксперт на час». План 3 из ProofReview.h, эфир без голосов клиентов.

Из unreal/ — python3 -B Tests/ProofClip.py <папка рендеров> [папка выдачи]
Вход — frames/0000.jpg…0191.jpg, proof-cuts.csv, proof.s16 и шесть t*.jpg.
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
INK, PAPER, MINT, DIM, AMBER = "#0b1720", "#fffaf1", "#80e5c5", "#afc1ce", "#ffc672"
HEADER = "tick,phase,elapsed,cut,lit,choice,step,offer,speaker,line,heard,clip,edit,assist".split(",")
ACTORS = {1: "УТЮГ", 2: "", 3: "ХАЛИФАКС", 4: "", 6: "", 8: "ЦАРЁВ",
          9: "", 10: "УТЮГ", 11: "", 12: "УТЮГ", 13: ""}
ITEMS = ("", "Диск БПАН", "Микрофон", "Часы")
# Каждая новая команда появляется в журнале со следующего такта.
SEGMENTS = [(0, 1), (384, 2), (421, 3), (805, 2), (841, 3), (1225, 2), (1261, 3), (1645, 2),
            (1693, 4), (1861, 6), (2065, 8), (2425, 9), (2617, 10), (3001, 11), (3145, 12), (3553, 13)]
BELL_MS = (800, 1400, 2000)
DETAILS = ((2.5, "После звонка Касперу", "Утюг слушает записи"),
           (20.5, "Без оттиска", "Сравнить фразу Халифакса"),
           (23.5, "Копия оценки", "Номер печати на трёх актах"),
           (27.3, "Копия оценки", "Клиенты согласились на эфир"),
           (16., "Промах", "Царёв предлагает помощь"),
           (25., "Копия и оттиск", "Совпала даже клякса"))


def face(size, bold=False):
    return ImageFont.truetype("DejaVuSans" + ("-Bold" if bold else "") + ".ttf", size)


BODY, SMALL, ACTOR, TITLE = face(19), face(12), face(14, True), face(20, True)


def lines(text):
    common = "Штучная работа. Второй нет."
    if text.endswith(common):
        return text.removesuffix(common).rstrip(), common
    if BODY.getlength(text) <= 546:
        return [text]
    words = text.split()
    options = [(" ".join(words[:k]), " ".join(words[k:])) for k in range(1, len(words))]
    pair = min(options, key=lambda p: max(map(BODY.getlength, p)))
    assert max(map(BODY.getlength, pair)) <= 546, text
    return pair


def envelope(samples):
    # Пики обоих каналов, один столбик на пиксель полосы.
    width = 548
    return [max(map(abs, samples[len(samples)*i//width:len(samples)*(i+1)//width]))
            for i in range(width)]


def sources(root):
    with (root / "proof-cuts.csv").open(encoding="utf-8-sig", newline="") as source:
        stream = csv.DictReader(source)
        assert stream.fieldnames == HEADER
        cues = list(stream)
    assert len(cues) == TICKS
    starts, segments = {}, []
    for tick, row in enumerate(cues):
        phase, clip = int(row["phase"]), int(row["clip"])
        assert int(row["tick"]) == tick and 163 <= int(row["cut"]) <= 180
        assert row["speaker"] == ACTORS[phase] and row["line"].strip() and None not in row
        assert int(row["offer"]) == 3 and int(row["choice"]) == (3 if phase >= 10 else 0)
        assert int(row["step"]) == (2 if phase >= 8 else 1 if phase == 6 else 0)
        assert int(row["edit"]) == (2 if phase >= 12 else 0) and row["assist"] == "0"
        assert int(row["heard"]) == sum(1 << i for i, stop in enumerate((805, 1225, 1645)) if tick >= stop)
        if not segments or segments[-1][1] != phase:
            segments.append((tick, phase))
        assert abs(float(row["elapsed"]) - (tick - segments[-1][0]) / HZ) < .001
        assert int(row["lit"]) == int(phase == 6 and tick - segments[-1][0] >= 168)
        if phase == 3:
            assert clip == 1 + int(tick >= 841) + int(tick >= 1261)
        starts.setdefault((3, clip) if phase == 3 else phase, tick)
    assert segments == SEGMENTS
    for text in {row["line"] for row in cues}:
        assert max(map(BODY.getlength, lines(text))) <= 546

    pcm = root / "proof.s16"
    assert pcm.stat().st_size == SECONDS * 48000 * 4
    channels = array.array("h")
    with pcm.open("rb") as source:
        channels.fromfile(source, SECONDS * 48000 * 2)
    if sys.byteorder != "little":
        channels.byteswap()
    assert all(max(map(abs, channels[side::2])) in range(400, 32767) for side in (0, 1))
    assert channels[0::2] != channels[1::2]

    # От первой фазы скрипа до конца звона. Сравнение до сжатия в AAC.
    common = None
    waves = {}
    for index, ms in enumerate(BELL_MS, 1):
        begin = starts[3, index] * 800
        tape = channels[begin:begin+3200*96]
        waves[index] = envelope(tape)
        sample = tape[(ms-409)*96:(ms+254)*96]
        if common is None:
            common = sample
        assert len(sample) == 663*96 and sample == common
        assert max(map(abs, tape[ms*96:(ms+12)*96])) > 4000
    for phase, ms in ((6, 1400), (8, 1130), (10, 2150)):
        offset = starts[phase] * 800 + (ms-409) * 96
        assert channels[offset:offset+663*96] == common
    for phase in (1, 12):
        begin = starts[phase] * 800
        assert max(map(abs, channels[begin:begin+96000])) > 240
    return cues, starts, waves


def shot(path):
    with Image.open(path) as image:
        assert image.size == (WIDTH, HEIGHT) and image.format == "JPEG", path
        return image.convert("RGB")


def caption(root, i, row, waves):
    page = Image.new("RGB", CANVAS, INK)
    page.paste(shot(root / f"frames/{i:04}.jpg"))
    d = ImageDraw.Draw(page)
    phase, elapsed = int(row["phase"]), float(row["elapsed"])
    clip = int(row["clip"])
    heard = int(row["heard"]).bit_count()
    speaker = row["speaker"] or {2: "ЗАПИСИ", 4: "ПРОВЕРКА", 6: "СВЕДЕНИЕ", 9: "УЛИКА",
                                 11: "ЭФИР", 13: "РЕШЕНИЕ"}[phase]
    note = {1: "Эксперт на час", 2: f"Прослушано {heard} из 3" if heard != 3 else "E    Сравнить",
            3: f"Запись {clip} из 3     /     {ITEMS[clip]}", 4: "1    Штучная работа. Второй нет.",
            6: "E    СЕЙЧАС" if row["lit"] == "1" else "E    В цветной зоне",
            8: "Скрип и звон совпали", 9: "3    Найти запись по оттиску",
            10: "Акт 3714", 11: "1    Оставить     2    Скрыть",
            12: "Голоса клиентов скрыты",
            13: "E    Завершить сверку" if elapsed >= .8 else "1    Другой метод"}[phase]
    bell = BELL_MS[clip-1] / 1000 if phase == 3 else 0.
    if phase == 3 and bell <= elapsed < bell + .20:
        note += "    ·    ЩЕЛЧОК"
    assert ACTOR.getlength(speaker) + ACTOR.getlength(note) < 533
    d.text((14, 248), speaker, MINT, ACTOR)
    d.text((562, 248), note, AMBER, ACTOR, anchor="ra")
    parts = lines(row["line"])
    for j, part in enumerate(parts):
        d.text((14, (269 if len(parts) > 1 else 278) + j*22), part, PAPER, BODY)
    if phase == 3:
        # Реальная огибающая дорожки без подсказки о расположении звона.
        x = 14 + round(547 * elapsed / 3.2)
        for column, peak in enumerate(waves[clip], 14):
            extent = min(6, round(peak / 1560))
            d.line((column, 323-extent, column, 323+extent), MINT if column <= x else "#49636f")
        if elapsed >= bell:
            hit = 14 + round(547 * bell / 3.2)
            d.rectangle((hit-1, 316, hit+1, 330), AMBER)
        d.rectangle((x-1, 316, x+1, 330), PAPER)
    elif phase == 6:
        x = 14 + round(547 * elapsed / 2.2)
        d.rectangle((14, 320, 561, 324), "#314350")
        d.rectangle((14 + round(547 * 1.4 / 2.2), 320, 561, 324), AMBER)
        d.rectangle((x-1, 317, x+1, 327), PAPER)
    footer = "№40   ·   Blender Cycles вне UE   ·   Авторские шумы C++   ·   Без озвучки   ·   6 к/с"
    assert SMALL.getlength(footer) < 548
    d.text((14, 333), footer, DIM, SMALL)
    d.rectangle((0, CANVAS[1]-3, WIDTH*(i+1)//FRAMES, CANVAS[1]-1), MINT)
    return page


def movie(root, cues, waves, target):
    # Включая стереодорожку и заголовки MP4. При превышении лимита
    # пересобираем из исходных кадров, сохраняя все 32 секунды.
    for quality, cap in ((25, 138), (28, 117)):
        args = ["ffmpeg", "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24",
                "-s", f"{WIDTH}x{CANVAS[1]}", "-r", str(FPS), "-i", "-",
                "-f", "s16le", "-ar", "48000", "-ac", "2", "-i", str(root / "proof.s16"),
                "-c:v", "libx264", "-threads", "3", "-crf", str(quality), "-maxrate", f"{cap}k",
                "-bufsize", "185k", "-preset", "medium", "-pix_fmt", "yuv420p",
                "-c:a", "aac", "-b:a", "56k", "-movflags", "+faststart", str(target)]
        with subprocess.Popen(args, stdin=subprocess.PIPE) as proc:
            for i in range(FRAMES):
                proc.stdin.write(caption(root, i, cues[i*STEP], waves).tobytes())
            proc.stdin.close()
            if proc.wait():
                raise RuntimeError("ffmpeg")
        if target.stat().st_size < 810_000:
            break
    assert 0 < target.stat().st_size < 810_000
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
    shots = [(1, .85, "В зале ожидания"), ((3, 1), 2.75, "Утюг слушает первую запись"),
             (6, 1.46, "Совмещение трёх дорожек"), (8, 2.04, "Царёв узнал скрип двери"),
             (10, .82, "Акт 3714"), (12, .9, "Голоса клиентов скрыты")]
    main = []
    for phase, elapsed, label in shots:
        i = round((starts[phase] / HZ + elapsed) * FPS)
        main.append((root / f"frames/{i:04}.jpg", f"00:{i / FPS:04.1f}    /    {label}"))
    sheet("№40    /    Эксперт на час", main, dest / "Proof.jpg")
    variants = [(root / f"t{time:.2f}.jpg", f"{route}    /    {label}") for time, route, label in DETAILS]
    sheet("№40    /    Другие варианты", variants, dest / "Details.jpg")


if __name__ == "__main__":
    source = Path(sys.argv[1])
    output = Path(sys.argv[2]) if len(sys.argv) == 3 else source
    output.mkdir(parents=True, exist_ok=True)
    rows, cuts, levels = sources(source)
    contacts(source, cuts, output)
    movie(source, rows, levels, output / "Proof.mp4")
