"""№74. Кадры Blender по входным событиям C++ и журналу 120 Гц."""
import csv
from pathlib import Path
import sys
from DuetClip import HZ, sheet


def read(root, plan):
    with (root / f"plan{plan}.csv").open(encoding="utf-8-sig", newline="") as src:
        rows = list(csv.DictReader(src))
    assert HZ == 120 and len(rows) == 42*HZ
    changes = []
    for tick, row in enumerate(rows):
        assert None not in row and int(row["tick"]) == tick
        phase = int(row["phase"])
        if not changes or changes[-1][1] != phase:
            changes.append((tick, phase))
        assert int(row["side"]) == (0 if tick < 960 else plan)
        assert int(row["braced"]) == (plan == 1 and tick >= 2556)
        assert int(row["pick"]) == (plan if tick >= 2622 else 0)
        assert 632 <= int(row["cut"]) <= 647
        assert bool(row["speaker"]) == (phase in (1, 3, 4, 6, 9))
    assert changes == list(zip((0, 864, 960, 1248, 1824, 2160, 2448, 2622, 3198, 4350), range(1, 11)))
    assert int(rows[1130]["cut"]) == 635+plan
    assert float(rows[1824]["roll"]) == (-15 if plan == 1 else 15)
    assert abs(float(rows[2160]["roll"])) < .21
    assert all(int(rows[t]["cut"]) == cut for t, cut in (
        (2448, 641), (2622, 642), (2699, 643), (2788, 644), (2911, 645), (3486, 646), (4350, 647)))
    assert rows[3198]["speaker"] == "ЦАРЁВ" and rows[3486]["speaker"] == "УТЮГ"
    assert ("рука" in rows[3486]["line"]) == (plan == 2)
    assert ("бате" in rows[4062]["line"]) == (plan == 1)


def run(root, dest):
    for plan in (1, 2):
        read(root, plan)
    def board(name, title, frames):
        sheet("№74   /   "+title, [(root / f"t{t:.2f}.jpg", label) for t, label in frames],
              dest / (name+".jpg"))
    board("Water", "Вместо взлёта", [
        (1.30, "Антон    /    «Носом на дома идём!»"),
        (11.30, "Утюг    /    «Фары вижу. Вниз пошли»"),
        (13.77, "Антон    /    «Крылья ровно. Помоги!»"),
        (21.98, "Крыло цепляет настил"),
        (22.91, "Удар о воду"),
        (35.80, "Утюг    /    «Скажи его бате. Обещал»")])
    board("Choices", "Курс и плечо", [
        (9.55, "Слева    /    Фары механика"),
        (9.56, "Справа    /    За косой"),
        (15.69, "Крен на левое крыло"),
        (17.50, "Утюг выровнял крылья"),
        (30.10, "Успел    /    «Я цел. Антона вижу»"),
        (30.11, "Опоздал    /    «Царь, рука не слушается»")])


if __name__ == "__main__":
    dest = Path(sys.argv[2])
    scene = Path(sys.argv[1])
    run(scene, dest)
    if len(sys.argv) >= 4:
        first = Path(sys.argv[3])
        pairs = []
        for t, before, after in [(7.73, "В окне темно", "Вид на берег и проходы"),
                                 (15.69, "Прибор вне кадра", "Крен на авиагоризонте"),
                                 (30.10, "Лицо срезано", "Реакция на голос Царёва")]:
            pairs.extend([(first/f"t{t:.2f}.jpg", before), (scene/f"t{t:.2f}.jpg", after)])
        sheet("№74   /   Правка камеры", pairs, dest / "Framing.jpg")

# Две версии одного плана, сравнение в исходном разрешении ролика.
if __name__ == "__main__" and len(sys.argv) == 5:
    from PIL import Image, ImageDraw
    from DuetClip import ACTOR, MINT, PAPER, INK, DIM
    page = Image.new("RGB", (980, 766), INK)
    pen = ImageDraw.Draw(page)
    pen.text((8, 12), "№74    /    Пальцы и крыло", PAPER, ACTOR)
    pen.text((972, 12), "Blender Cycles   ·   Сетки C++   ·   Вне UE", DIM, ACTOR, anchor="ra")
    for row, (t, a, b) in enumerate([
            (21.2, "Лямка проходит сквозь пальцы", "Кисть перед лямкой"),
            (21.4, "При нажатии пальцы скрыты", "Щелчок замка"),
            (22., "Лестница проходит сквозь крыло", "Край настила подламывается")]):
        for col, label in enumerate([a, b]):
            x, y = 8+484*col, 45+row*239
            with Image.open(Path(sys.argv[3+col])/f"t{t:.2f}.jpg") as frame:
                assert frame.size == (480, 200)
                page.paste(frame, (x, y))
            pen.text((x+5, y+207), ("До" if not col else "После")+"    /    "+label,
                     MINT if col else PAPER, ACTOR)
    page.save(dest / "Contact.jpg", quality=85, optimize=True)
