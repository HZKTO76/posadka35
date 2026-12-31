"""Из unreal/. Отчёт по переданным PCM и стенд для проверки отсутствующих ключей."""
from collections import Counter
import csv
from pathlib import Path
import subprocess
import sys
import tempfile

from VoiceDelivery import accept, schedule


def run(out):
    voices = Path("Content/PosadkaStory/Voices")
    orders = schedule()
    checks = (("chapter-speech", "present", "1"), ("chapter-takes", "status", "mixed"),
              ("keys-takes", "status", "mixed"))
    mixed, seen = set(), set()
    for name, column, success in checks:
        with (out / (name + ".csv")).open(encoding="utf-8") as src:
            for line in csv.DictReader(src):
                key = line["key"]
                if not key.startswith(("m", "keys_")):
                    continue  # архив №47
                assert key not in seen
                seen.add(key)
                if line[column] == success:
                    mixed.add(key)
    assert seen == {row["key"] for group in orders.values() for row in group}
    print("key,speaker,duration_ms,peak_dbfs,rms_dbfs")
    left = Counter()
    with (out / "voices.csv").open("w", newline="", encoding="utf-8") as dst:
        table = csv.writer(dst, lineterminator="\n")
        table.writerow(("scene", "key", "role", "limit_ms", "duration_ms", "status"))
        for scene, group in orders.items():
            missing = accept(scene, group, voices / scene)
            for row in group:
                key = row["key"]
                present = key not in missing
                assert (key in mixed) == present, (scene, key)
                pcm = voices / scene / (key + ".pcm")
                table.writerow((scene, key, row["speaker"], row["limit_ms"],
                                f"{pcm.stat().st_size/48:.2f}" if present else "",
                                "mixed" if present else "missing"))
                if not present:
                    left[row["speaker"]] += 1
    print("Missing by role", dict(left), file=sys.stderr)
    print(f"{len(mixed)} mixed / {len(seen)} requested, {sum(left.values())} missing", file=sys.stderr)
    # Временный каталог вне Content игры. Короткие импульсы на краях окна
    # проверяют, что загрузчик принимает файл предельной длины без усечения.
    with tempfile.TemporaryDirectory(dir=out) as tmp:
        root = Path(tmp) / "Content/PosadkaStory/Voices"
        for scene in orders:
            (root / scene).mkdir(parents=True)
        for full in (False, True):
            if full:
                for scene, group in orders.items():
                    for row in group:
                        # Тишина между импульсами читается нулями. Длина окна
                        # сохраняется, даже когда все сцены проверяем одновременно.
                        size = 48 * row["limit_ms"]
                        with (root / scene / (row["key"] + ".pcm")).open("wb") as probe:
                            probe.truncate(size)
                            for offset in (192, size - 384):
                                probe.seek(offset)
                                probe.write(b"\x00\x50\x00\xb0" * 48)
            for exe in ("ChapterSpeech", "KeysTakes", "ChapterTakes"):
                folder = root / "Keys" if exe == "KeysTakes" else root
                subprocess.run([str((out / exe).resolve()), folder], check=True, stdout=subprocess.DEVNULL)


if __name__ == "__main__":
    run(Path(sys.argv[1]))
