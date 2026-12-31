"""Из unreal/ — bash Tests/ChapterTakes.sh Content/PosadkaStory/Voices Saved/Sync Docs/Handoff

Третий аргумент включает сверку поставки №49–63. Окно идентифицируют фаза,
начало, конец, ключ и роль. Повторное исполнение этого окна в другой ветке
увеличивает mixed_slots, но не windows. Длина PCM16 24 кГц измеряется до округления.
Сопоставляем назначения ролей и строки титров, без распознавания речи.
"""
from collections import Counter, defaultdict
import csv
from pathlib import Path
import sys

from ElevenTakes import sheet

# Нулевой элемент — каталог, остальные совпадают с Phase/Event после Idle/None.
PHASES = (
    "Contract Entry Desk Read Case Tape Stamp Miss Seal Choose Answer Review",
    "Window Entry Ticket Scan Wrong Proof Choose Answer Review",
    "Studio Entry Desk Listen Cue Miss Mix Choose Answer Review",
    "Advance Entry Bench Inspect Choose Tune Trial Live Answer Review",
    "BankYard Start MissingSub MissingKit Live Fork Raise Bypass TooLow Slow Pass Call NoCall Arrive",
    "BusStop Entry Observe Check Choose Answer Signal Miss Depart Review",
    "Courtesy Entry Blackout Switch Listen Choose Grip Slip Help Leave Review",
    "Brace Entry Ready Fall Result Lift Choose First Next Second Exit Review",
    "Eight Entry Ready Lead Count Slip Reply Choose Wait Leave Review",
    "Escape Start Keys Witness All Yard Bypass Near Seen Slow Switch Lost Found Clear Arrive",
    "Fund Entry Bench Inspect Choose Answer Review",
    "Suite Entry Desk Wrong Card Choose Answer Night Signal Support Review",
    "Cylinder Intro Song Own Rent Kept Missed Done Whole Clip Vintage Bad",
    "Tour Entry Desk Poster Ledger Phone Match Wrong Reveal Decide Warn Quiet Joint Stamp Torn Lost Review",
    "Solo Entry Choose Till Count Live Miss Retry Verse Call Review",
)

TITLES = dict(Tsarev="ЦАРЁВ", Utug="УТЮГ", Anton="АНТОН", Vika="ВИКА", Victoria="ВИКТОРИЯ",
              Kasper="КАСПЕР", Guard="СТОРОЖ", Bpanchik="БПАНЧИК", Cashier="КАССИР", Elder="СТАРИК", Roma="РОМА")


def planned(path):
    windows = set()
    with path.open(encoding="utf-8-sig", newline="") as src:
        for row in csv.DictReader(src):
            if not row["key"] or row.get("silent") == "1":
                continue
            start = int(row.get("in_ms", row.get("start_ms")))
            stop = int(row.get("out_ms", row.get("end_ms")))
            windows.add((row.get("phase", row.get("event")), start, stop, row["key"], row["speaker"]))
    return windows


def scene(number, phases, handoff, slots, takes):
    folder = handoff / phases[0]
    expected = planned(folder / (phases[0].lower() + "-lines.csv"))
    order = {r["key"]: r for r in sheet(folder / f"lines{number}.json")}
    assert set(order) == {k for k, t in takes.items() if int(t["chapter"]) == number}
    own = len(order)
    if number == 49:
        replay, = (r for r in sheet(handoff / "OpenAir/lines48.json") if r["key"] == "m48_both")
        order[replay["key"]] = replay

    actual, counts = set(), Counter()
    pause = ""
    for phase, start, limit, key, actor, title, words, size, silence in slots:
        phase, start, limit, size = map(int, (phase, start, limit, size))
        assert 0 < phase < len(phases)
        assert order[key] == dict(key=key, speaker=actor, text=words, limit_ms=limit), (number, key, words)
        # В новых сценах HUD получает Word.Actor напрямую из Take::Say.
        if number not in (59, 60, 62, 63):
            assert title == ("ЗАПИСЬ" if key == "m48_both" else TITLES[actor]), (number, key, title)
        assert size == int(takes[key]["bytes"]) and size % 2 == 0 and 4800 <= size <= 48 * limit, key
        if key == "m60_knock":
            assert 900 * 24 <= int(silence) < 1000 * 24
            pause = f"{int(silence)/24:.3f}"
        else:
            assert int(silence) == 0
        actual.add((phases[phase], start, start + limit, key, actor))
        counts[key] += 1
    assert actual == expected, (number, actual ^ expected)
    assert set(counts) == set(order), (number, set(counts) ^ set(order))
    for key, count in counts.items():
        t = takes[key]
        assert t["status"] == "mixed"
        if key != "m48_both":
            assert count == int(t["mixed_slots"]) == int(t["reads"]) == int(t["requests"]), key

    roles = Counter(r["speaker"] for r in order.values())
    limit, = {r["limit_ms"] for r in order.values()}
    longest = max(int(takes[k]["bytes"]) for k in order)
    return [number, own, len(order)-own, len(actual), len(slots), len(roles), roles["Vika"], roles["Victoria"],
            limit, f"{longest/48:.3f}", f"{limit-longest/48:.3f}", pause]


def main(out, handoff):
    slots = defaultdict(list)
    with (out / "chapter-slots.tsv").open(encoding="utf-8", newline="") as src:
        for number, *row in csv.reader(src, delimiter="\t", quoting=csv.QUOTE_NONE):
            slots[int(number)].append(row)
    with (out / "chapter-takes.csv").open(encoding="utf-8", newline="") as src:
        takes = {r["key"]: r for r in csv.DictReader(src)}
    assert set(slots) == set(range(49, 64))
    rows = [scene(n, p.split(), handoff, slots[n], takes) for n, p in enumerate(PHASES, 49)]
    with (out / "chapter-sync.csv").open("w", encoding="utf-8", newline="") as dst:
        writer = csv.writer(dst, lineterminator="\n")
        writer.writerow("chapter own_pcm reused_pcm windows mixed_slots roles vika victoria "
                        "limit_ms max_pcm_ms min_spare_ms knock_silence_ms".split())
        writer.writerows(rows)
    print(f"ChapterSync: {sum(r[1] for r in rows)} PCM, {sum(r[3] for r in rows)} windows, "
          f"{sum(r[4] for r in rows)} mixed slots", file=sys.stderr)


if __name__ == "__main__":
    main(Path(sys.argv[1]), Path(sys.argv[2]))
