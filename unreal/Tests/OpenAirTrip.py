"""Сравнение проходов по журналу из ChapterMode --openair-trip, --studio-trip, --advance-trip, --bank-trip, --hotel-trip, --cinema-trip и --airfield-trip / --silence-trip / --signal-trip / --wharf-trip."""
import csv
from pathlib import Path
import sys


def compare(path, last_page=49):
    assert last_page in (49, 52, 55, 60, 64, 69, 74, 77, 81, 85)
    with Path(path).open(encoding="utf-8", newline="") as source:
        rows = list(csv.DictReader(source))
    runs = {}
    for row in rows:
        key = int(row["route"]), int(row["hz"])
        runs.setdefault(key, []).append(row)
    assert set(runs) == {(r, hz) for r in range(3) for hz in (30, 60, 120)}
    largest = 0.
    for route in range(3):
        ref = runs[route, 30]
        assert ref[0]["page"] == "1" and ref[-1]["page"] == str(last_page)
        assert ref[-1]["driver"] == ("Утюг" if last_page == 49 or (last_page == 52 and route == 1) else "Царёв")
        assert {int(r["page"]) for r in ref} >= set(range(46, last_page + 1))
        assert all(r["reader"] == "0" for r in ref)
        for hz in (60, 120):
            for sample, other in zip(ref, runs[route, hz], strict=True):
                for field in ("page", "point", "driver", "reader", "decisions"):
                    assert sample[field] == other[field], (field, sample, other)
                for field in ("x_m", "y_m"):
                    delta = abs(float(sample[field]) - float(other[field]))
                    assert delta < .1, (field, sample, other)
                    largest = max(largest, delta)
    assert len({runs[r, 30][-1]["decisions"] for r in range(3)}) == 3
    print(f"{len(rows)} checkpoints, {len(runs)} runs, max axis delta {largest:.3f} m")


if __name__ == "__main__":
    compare(sys.argv[1], int(sys.argv[2]) if len(sys.argv) > 2 else 49)
