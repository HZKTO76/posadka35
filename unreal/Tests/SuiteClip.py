"""№60. «Два люкса», экспорт из C++ и Blender Cycles, без голосов.

SuiteClip.py ПАПКА_ЭКСПОРТА [ПАПКА_ВЫДАЧИ] [--sheet]
Для каждого плана 2, затем 1 нужен planN.csv из SuiteExport DATA UTUG OUT N -1.
После StarletView.py --suite 2 --times 28.5 30.25 46 переименовать t*.jpg в p2-*.jpg.
Для плана 1 — --sequence либо те же три --times для одного листа. Аудио от плана 1.
"""
import argparse
import array
import bisect
import csv
import json
from pathlib import Path
import subprocess
import sys

from PIL import Image, ImageDraw
from DuetClip import (ACTOR, AMBER, BODY, CANVAS, DIM, HEIGHT, HZ, INK, MINT, PAPER, SMALL,
                      WIDTH, lines, sheet, shot)

DURATION, FPS = 49, 4
STEP = HZ // FPS
START = (0, 864, 960, 1536, 1680, 2256, 2400, 3264, 4128, 4320, 5184, 5760)
PHASE = (1, 2, 4, 2, 4, 5, 6, 7, 8, 9, 10, 10)


def sequence(source, plan):
    with (source/f"plan{plan}.csv").open(encoding="utf-8-sig", newline="") as stream:
        rows = list(csv.DictReader(stream))
    assert len(rows) == HZ*DURATION
    same = plan == 1
    answer = ("ЦАРЁВ", "УТЮГ", "ВИКА") if same else ("УТЮГ", "ВИКА", "ЦАРЁВ")
    actors = (("ВИКА", "УТЮГ", "ЦАРЁВ"), (), ("ЦАРЁВ", "ВИКА"), (), ("УТЮГ", "ВИКА"), (),
              answer, ("ЦАРЁВ", "УТЮГ", "ЦАРЁВ"), (), ("УТЮГ", "ЦАРЁВ", "УТЮГ"), ("ЦАРЁВ", "УТЮГ"), ())
    dusk = ((382, 383, 387), (388, 390, 389), (392,), (392, 389, 390), (389, 395), (395,))
    apart = ((383, 387, 382), (393, 392, 393), (392,), (392, 393, 394), (391, 394), (394,))
    cuts = ((381, 383, 382), (384,), (385, 382), (384,), (386, 383), (384,)) + (dusk if same else apart)
    for tick, row in enumerate(rows):
        k = bisect.bisect_right(START, tick)-1
        part = (tick-START[k])//288 if actors[k] else 0
        elapsed = (tick-START[k])/HZ if actors[k] else 4.8 if k == 11 else 0.
        if k == 8:
            elapsed = max(0, tick-4224)/HZ
        assert int(row["tick"]) == tick and int(row["phase"]) == PHASE[k]
        assert int(row["cut"]) == cuts[k][part] and abs(float(row["elapsed"])-elapsed) < .001
        assert int(row["seen"]) == int(tick >= 1536)+2*int(tick >= 2256)
        assert int(row["utug"]) == int(tick >= 1536)
        assert int(row["pick"]) == (plan if tick >= 2400 else 0)
        assert int(row["helped"]) == int(tick >= 4320)
        assert int(row["silent"]) == int(not same and k in (7, 9, 10))
        assert row["speaker"] == (actors[k][part] if actors[k] else "")
        assert None not in row and bool(row["line"].strip()) == bool(actors[k])
    for line in {r["line"] for r in rows}:
        lines(line)
    return rows


def check_audio(source):
    pcm = array.array("h", (source/"suite.s16").read_bytes())
    if sys.byteorder != "little":
        pcm.byteswap()
    assert len(pcm) == DURATION*96000 and max(map(abs, pcm)) < 32767
    assert pcm[::2] != pcm[1::2]
    for i, (start, end) in enumerate(zip(START, (*START[1:], DURATION*HZ))):
        samples = pcm[start*800:end*800]
        if i in (1, 3, 5, 8, 11):
            assert not any(samples)
        else:
            assert max(map(abs, samples)) > 400


def caption(root, i, row):
    page = Image.new("RGB", CANVAS, INK)
    page.paste(shot(root/f"frames/{i:04}.jpg"))
    d = ImageDraw.Draw(page)
    phase, other = int(row["phase"]), int(row["utug"])
    label = row["speaker"] or {2: "УТЮГ" if other else "ЦАРЁВ", 5: "ВЫБОР", 8: "УТЮГ", 10: "УТРО"}[phase]
    detail = {1: "Гостиница «Север»", 2: "Назвать фамилию",
              4: "02    Соколов" if other else "01    Воронов",
              5: "Бронь на двоих", 6: "Четвёртый этаж",
              7: "Люкс 403", 8: "Два удара по столу",
              9: "Два удара    /    0,80 с" if i == 144 else "Люкс 403", 10: "Вступление для трека"}[phase]
    text = row["line"]
    if not text:
        text = {2: "1    Воронов          2    Соколов",
                5: "1    Один люкс          2    Разные этажи",
                8: "E    Первый удар" if i*STEP < 4224 else "E    Второй удар через 0,8 с",
                10: "E   Дальше      1   Повторить ночь      Tab   Выбор"}[phase]
    assert ACTOR.getlength(label+detail) < WIDTH-44
    d.text((14, HEIGHT+9), label, MINT, ACTOR)
    d.text((562, HEIGHT+9), detail, AMBER, ACTOR, anchor="ra")
    parts = lines(text)
    for k, line in enumerate(parts):
        d.text((14, (270 if len(parts) > 1 else 280)+22*k), line, PAPER, BODY)
    # 4 кадра/с. Момент попадания ровно на границе фаз, поэтому
    # оставляем шкалу на первом кадре ответа и отмечаем второй ввод.
    if 4224 <= i*STEP <= 4320:
        d.rectangle((14, 320, 561, 324), "#314350")
        d.rectangle((348, 320, 555, 324), AMBER)
        x = 14 + 547*(i*STEP-4224)/HZ
        d.rectangle((x-2, 317, x+2, 327), MINT if i*STEP == 4320 else PAPER)
    footer = "№60    ·    Blender Cycles вне UE    ·    Шумы из C++    ·    Без озвучки"
    assert SMALL.getlength(footer) < 548
    d.text((14, 333), footer, DIM, SMALL)
    d.rectangle((0, CANVAS[1]-3, WIDTH*(i+1)*STEP//(HZ*DURATION), CANVAS[1]-1), MINT)
    return page


def movie(root, rows, target, *, draw=caption, stem="suite", duration=DURATION):
    for quality, cap in ((24, 108), (28, 85)):
        cmd = ["ffmpeg", "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24",
               "-s", f"{WIDTH}x{CANVAS[1]}", "-r", str(FPS), "-i", "-",
               "-f", "s16le", "-ar", "48000", "-ac", "2", "-i", str(root/f"{stem}.s16"),
               "-c:v", "libx264", "-threads", "3", "-crf", str(quality), "-maxrate", f"{cap}k",
               "-bufsize", "140k", "-preset", "medium", "-pix_fmt", "yuv420p",
               "-c:a", "aac", "-b:a", "48k", "-movflags", "+faststart", str(target)]
        with subprocess.Popen(cmd, stdin=subprocess.PIPE) as proc:
            for i in range(duration*FPS):
                proc.stdin.write(draw(root, i, rows[i*STEP]).tobytes())
            proc.stdin.close()
            if proc.wait():
                raise RuntimeError("ffmpeg")
        if target.stat().st_size < 930_000:
            break
    assert 0 < target.stat().st_size < 930_000
    video, audio = json.loads(subprocess.check_output(["ffprobe", "-v", "error", "-of", "json",
        "-show_streams", str(target)]))["streams"]
    assert video["codec_name"] == "h264" and int(video["nb_frames"]) == duration*FPS
    assert audio["codec_name"] == "aac" and audio["channels"] == 2 and audio["sample_rate"] == "48000"
    assert all(abs(float(s["duration"])-duration) < .03 for s in (video, audio))
    print(f"{target.name}   {target.stat().st_size} bytes   CRF {quality}")


def compare(source, output):
    def still(t):
        path = source/f"frames/{round(t*FPS):04}.jpg"
        return path if path.exists() else source/f"t{t:.2f}.jpg"
    sheet("№60   /   Два люкса", [
        (still(28.5), "Один номер   /   Царёв просит оставить его у больницы"),
        (source/"p2-28.50.jpg", "Разные этажи   /   «Ты поднялся?»"),
        (still(30.25), "Утюг слышит, как друг разговаривает во сне"),
        (source/"p2-30.25.jpg", "«Да. Тебе отсюда крышу Читырки видно?»"),
        (still(46), "После двух ударов по столу"),
        (source/"p2-46.00.jpg", "После сообщения   /   «Утром у машины запишем начисто»"),
    ], output/"Suite.jpg")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("source", type=Path)
    cli.add_argument("output", type=Path, nargs="?")
    cli.add_argument("--sheet", action="store_true", help="Только сравнительный лист")
    args = cli.parse_args()
    dest = args.output or args.source
    dest.mkdir(parents=True, exist_ok=True)
    main, alternate = (sequence(args.source, i) for i in (1, 2))
    assert main[:2400] == alternate[:2400]
    compare(args.source, dest)
    if not args.sheet:
        check_audio(args.source)
        movie(args.source, main, dest/"Suite.mp4")
