"""№40 «Эксперт на час». Сравнение повторов из настоящего TickProofDeck вне UE."""
import csv
from pathlib import Path
import sys


def check(folder):
    with (folder / 'proof-runs.csv').open(encoding='utf-8', newline='') as source:
        rows = list(csv.DictReader(source))
    by_case, copies = {}, set()
    for row in rows:
        assert None not in row and all(row.values())
        hz, clue, offer, shop, mark, pick, edit, method, seq, frame, misses, size, ready, extra = (
            int(row[name]) for name in (
                'hz', 'clue', 'offer', 'shop', 'mark', 'pick', 'edit', 'method',
                'sequence', 'pressed_frame', 'misses', 'slot', 'ready_frames', 'extra41'))
        assert hz in (30, 60, 120) and clue in (1, 2, 3)
        assert 1 <= offer <= 2 + (clue == 3) and 1 <= shop <= 2 + (clue == 1)
        assert mark in (0, 1) and 1 <= pick <= 1 + mark + (offer != 1)
        assert edit in (1, 2) and method in (0, 1, 2) and misses == int(method != 0)
        assert sorted(str(seq)) == list('123') and size <= 128
        assert ready * 5 == hz * 4 and extra == int(clue == 2 or edit == 2 or pick != 1)
        # Во второй попытке последняя разрешённая точка на кадр раньше границы.
        assert (frame + (method == 1)) * 5 == (7, 11, 40)[method] * hz
        copies.add(seq)
        key = clue, offer, shop, mark, pick, edit, method
        trials = by_case.setdefault(key, {})
        assert hz not in trials
        trials[hz] = seq, misses, size, extra
    assert len(copies) == 6 and len(by_case) == 396 and len(rows) == 1188
    for key, trials in by_case.items():
        assert set(trials) == {30, 60, 120} and len(set(trials.values())) == 1, key
    print(f"Proof 30/60/120 Hz: {len(rows)} runs, {len(by_case)} matching histories, "
          f"{len(copies)} orders, max D40 slot {max(int(r['slot']) for r in rows)} bytes.")


if __name__ == '__main__':
    check(Path(sys.argv[1]))
