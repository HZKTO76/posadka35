"""№75. Собирает листы Blender из планов с проверенным временем и источником."""
import csv
from pathlib import Path
import sys
from DuetClip import HZ, sheet


def read(root, plan):
    with (root / f"plan{plan}.csv").open(encoding="utf-8-sig", newline="") as src:
        rows = list(csv.DictReader(src))
    assert HZ == 120 and len(rows) == 35*HZ
    cuts = set()
    for tick, row in enumerate(rows):
        assert None not in row and int(row["tick"]) == tick
        hurt = plan <= 2
        assert int(row["hurt"]) == hurt
        if hurt:
            assert int(row["caught"]) == (tick >= (1215 if plan == 1 else 1479))
        else:
            assert int(row["phase"]) not in (2, 3) and row["caught"] == "0"
        assert int(row["pick"]) == ((2 if hurt else 1) if tick >= (1908 if hurt else 1080) else 0)
        cut = int(row["cut"])
        cuts.add(cut)
        assert 648 <= cut <= 661
        if cut in (648, 654, 659):
            assert row["speaker"] == "ЦАРЁВ"
        elif cut in (649, 652, 657, 658, 660):
            assert row["speaker"] == "УТЮГ"
        elif cut in (650, 656):
            assert row["speaker"] == "АНТОН"
        else:
            assert not row["speaker"]
    assert (657 in cuts) == bool(plan % 2)
    assert (651 in cuts) == (652 in cuts) == (plan <= 2)
    return cuts


def run(root, out, first=None, fixed=None):
    assert set.union(*(read(root, plan) for plan in range(1, 5))) == set(range(648, 662))

    def board(name, title, frames):
        sheet("№75    /    "+title, [(root / f"t{t:.2f}.jpg", label) for t, label in frames],
              out / (name+".jpg"))

    board("Pier", "Дыши, брат", [
        (1.40, "Царёв    /    «Скажем. Вместе. Дыши, брат»"),
        (4.40, "Утюг    /    «Правую не чувствую»"),
        (9.62, "Бросок с понтона"),
        (10.28, "Круг лёг в досягаемости левой руки"),
        (22.90, "Царёв помогает другу подняться"),
        (33.10, "После спасения")])
    board("Routes", "От кого остался трос", [
        (9.04, "Недолёт    /    Царёв выбирает линь"),
        (11.70, "Попадание    /    «Левой держу»"),
        (10.17, "Троса нет    /    За борт"),
        (17.17, "Механик выжил    /    Его трос"),
        (23.99, "Механик вернул телефон Бпанчика"),
        (19.08, "Без телефона    /    «Помнишь его первый дубль?»")])
    if first:
        pairs = []
        for t, before, after in [
                (4.40, "До    /    Пересвет на крыле", "После    /    Дальний свет и рябь"),
                (14.20, "До    /    Голова выходит за рамку", "После    /    Выбор лодки"),
                (23.99, "До    /    Палец прошёл сквозь чехол", "После    /    Хват телефона")]:
            pairs += [(first / f"t{t:.2f}.jpg", before), (root / f"t{t:.2f}.jpg", after)]
        sheet("№75    /    Первые и новые кадры", pairs, out / "Contact.jpg")

    if fixed:
        pairs = []
        for t, label in [(4.40, "У крыла"), (11.70, "Левая рука"), (22.90, "Подъём в лодку")]:
            pairs.extend([(fixed / f"t{t:.2f}.jpg", f"До    /    {label}"),
                          (root / f"t{t:.2f}.jpg", f"После    /    {label}")])
        sheet("№75    /    Одна камера", pairs, out / "Locked.jpg")


if __name__ == "__main__":
    run(*map(Path, sys.argv[1:]))
