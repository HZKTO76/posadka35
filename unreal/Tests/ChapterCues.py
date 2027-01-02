"""Сопоставление игрового CSV №41–46 с независимыми листами актёров."""
import argparse
import csv
import json
from collections import Counter, defaultdict
from pathlib import Path


def check(csv_file, voices):
    source = Path(__file__).resolve().parents[1] / "Docs" / "Handoff" / "Convoy"
    expected = {}
    for chapter, count in enumerate((39, 24, 15, 25, 27, 18), 41):
        sheet = json.loads((source / f"lines{chapter}.json").read_text(encoding="utf-8"))
        assert len(sheet) == count, chapter
        for line in sheet:
            key = line["key"]
            assert key.startswith(f"m{chapter}_") and key not in expected, key
            expected[key] = (chapter, line["speaker"], line["text"], line["limit_ms"])

    windows = defaultdict(set)
    with csv_file.open(encoding="utf-8", newline="") as stream:
        for row in csv.DictReader(stream):
            key = row["key"]
            actual = (int(row["chapter"]), row["speaker"], row["text"], int(row["limit_ms"]))
            assert actual == expected[key], (key, expected[key], actual)
            event = (int(row["scene"]), row["phase"], int(row["phase_ms"]), int(row["start_ms"]))
            assert event not in windows[key], (key, event)
            windows[key].add(event)

    assert windows.keys() == expected.keys(), windows.keys() ^ expected.keys()
    # В №44 один четырёхсекундный дубль. В №46 два независимых запуска,
    # у каждого начало вновь в нуле, даже когда титр на второй секунде.
    for key, events in windows.items():
        if key in ("m43_protection", "m43_paid"):
            at = 0 if key == "m43_protection" else 2000
            assert events == {(43, "Voices", at, at), (43, "Preview", at, at), (44, "Replay", at, at),
                              (46, "Preview", at, 0), (46, "Play", at, 0)}, (key, events)
        else:
            (scene, _, at, start), = events
            assert scene == expected[key][0] and at == start, (key, events)
    print(f"ChapterCues: {len(windows)} keys, {sum(map(len, windows.values()))} windows")

    if voices is not None:
        assert voices.is_dir(), voices
        found = Counter()
        for key, (chapter, _, _, limit) in expected.items():
            path = voices / str(chapter) / f"{key}.pcm"
            if path.exists():
                size = path.stat().st_size
                assert size % 2 == 0 and 4800 <= size <= 48 * limit, (path, size)
                found[chapter] += 1
        print("PCM16 LE 24 kHz", sum(found.values()), sorted(found.items()))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("csv_file", type=Path)
    parser.add_argument("voices", nargs="?", type=Path, help="каталог PosadkaStory/Voices")
    args = parser.parse_args()
    check(args.csv_file, args.voices)
