"""Приёмка реплик из ElevenLabs. Из unreal/ — python3 -B Tests/VoiceDelivery.py --help"""
import argparse
import contextlib
import hashlib
import json
from array import array
from collections import Counter
from itertools import chain
import math
from pathlib import Path
import subprocess
import sys

from ElevenTakes import REEL37, sheet, validate

BASE = Path(__file__).resolve().parents[1]
SHEETS = BASE / "Docs/Handoff/Convoy"
VOICES = BASE / "Content/PosadkaStory/Voices"
FIRST = ("47", "Keys", "46", "45", "44", "43", "42", "41")
PARTS = (*FIRST, "48", "49", "50", "51", "52", "53", "54", "55", "56", "57", "58", "59", "60", "61", "62", "63", "64", "65", "66", "67", "68", "69", "70", "71", "72", "73", "74", "75", "76", "77", "78", "79", "80", "81", "82", "83", "84", "85", "86", "87", "88", "89", "90", "91", "92", "93")
ARCHIVE = {"start", "swap", "breakdown", "rescue", "solo", "crew", "finish"}


def reel37():
    rows = sheet(SHEETS.parent / "NightTake/lines37_reel.json")
    if {r["key"] for r in rows} != set(REEL37):
        raise ValueError("Нужны все девять ключей съёмки №37")
    if len({(r["speaker"], r["text"]) for r in rows}) != len(rows):
        raise ValueError("Повтор реплики одного исполнителя в №37")
    return rows


def schedule(*, include_reel=True):
    sections = {part: sheet(SHEETS / ("lines_keys.json" if part == "Keys" else f"lines{part}.json"))
                for part in FIRST}
    hall = SHEETS.parent / "OpenAir"
    sections["48"] = sheet(hall / "lines48.json") + sheet(hall / "crowd48.json", speakers=("Crowd",))
    sections["49"] = sheet(SHEETS.parent / "Contract/lines49.json")
    sections["50"] = sheet(SHEETS.parent / "Window/lines50.json")
    sections["51"] = sheet(SHEETS.parent / "Studio/lines51.json")
    sections["52"] = sheet(SHEETS.parent / "Advance/lines52.json")
    sections["53"] = sheet(SHEETS.parent / "BankYard/lines53.json")
    sections["54"] = sheet(SHEETS.parent / "BusStop/lines54.json")
    sections["55"] = sheet(SHEETS.parent / "Courtesy/lines55.json")
    sections["56"] = sheet(SHEETS.parent / "Brace/lines56.json")
    sections["57"] = sheet(SHEETS.parent / "Eight/lines57.json")
    sections["58"] = sheet(SHEETS.parent / "Escape/lines58.json")
    sections["59"] = sheet(SHEETS.parent / "Fund/lines59.json")
    sections["60"] = sheet(SHEETS.parent / "Suite/lines60.json")
    sections["61"] = sheet(SHEETS.parent / "Cylinder/lines61.json")
    sections["62"] = sheet(SHEETS.parent / "Tour/lines62.json")
    sections["63"] = sheet(SHEETS.parent / "Solo/lines63.json")
    sections["64"] = sheet(SHEETS.parent / "Cinema/lines64.json")
    sections["65"] = sheet(SHEETS.parent / "Heir/lines65.json")
    sections["66"] = sheet(SHEETS.parent / "Score/lines66.json")
    sections["67"] = sheet(SHEETS.parent / "Meet/lines67.json")
    sections["68"] = sheet(SHEETS.parent / "Left/lines68.json")
    sections["69"] = sheet(SHEETS.parent / "Airlift/lines69.json")
    sections["70"] = sheet(SHEETS.parent / "Midnight/lines70.json")
    sections["71"] = sheet(SHEETS.parent / "Relay/lines71.json")
    sections["72"] = sheet(SHEETS.parent / "Cargo/lines72.json")
    sections["73"] = sheet(SHEETS.parent / "Apron/lines73.json")
    sections["74"] = sheet(SHEETS.parent / "Backwater/lines74.json")
    sections["75"] = sheet(SHEETS.parent / "Pier/lines75.json")
    sections["76"] = sheet(SHEETS.parent / "Silence/lines76.json")
    sections["77"] = sheet(SHEETS.parent / "Lot/lines77.json")
    sections["78"] = sheet(SHEETS.parent / "Spool/lines78.json")
    sections["79"] = sheet(SHEETS.parent / "Halt/lines79.json")
    sections["80"] = sheet(SHEETS.parent / "Reel/lines80.json")
    sections["81"] = sheet(SHEETS.parent / "Line/lines81.json")
    sections["82"] = sheet(SHEETS.parent / "Gift/lines82.json")
    sections["83"] = sheet(SHEETS.parent / "Wharf/lines83.json")
    sections["84"] = sheet(SHEETS.parent / "Price/lines84.json")
    sections["85"] = sheet(SHEETS.parent / "Grace/lines85.json")
    sections["86"] = sheet(SHEETS.parent / "Roof/lines86.json")
    sections["87"] = sheet(SHEETS.parent / "Rocco/lines87.json")
    sections["88"] = sheet(SHEETS.parent / "Rotor/lines88.json")
    sections["89"] = sheet(SHEETS.parent / "Landing/lines89.json")
    sections["90"] = sheet(SHEETS.parent / "Pardon/lines90.json")
    sections["91"] = sheet(SHEETS.parent / "Desk/lines91.json")
    sections["92"] = sheet(SHEETS.parent / "Terms/lines92.json")
    sections["93"] = sheet(SHEETS.parent / "Summit/lines93.json")
    if include_reel:
        sections["37"] = reel37()
    lines = list(chain.from_iterable(sections.values()))
    if len({line["key"].casefold() for line in lines}) != len(lines):
        raise ValueError("Повтор ключа в листах")
    if len({(line["speaker"], line["text"]) for line in lines}) != len(lines):
        raise ValueError("Повтор реплики одного исполнителя")
    for part, group in sections.items():
        prefix = "keys_" if part == "Keys" else f"m{part}_"
        for line in group:
            if not line["key"].startswith(prefix):
                raise ValueError(line["key"])
    return sections


def inspect(data, line):
    validate(data, line)
    pcm = array("h", data)
    if sys.byteorder == "big":
        pcm.byteswap()
    if line["key"] == "m60_knock":
        # Как в ChapterSync::Knock, сохраняем паузу под оба удара без сдвига дубля.
        first = next((i for i, sample in enumerate(pcm) if sample), None)
        if first is None or not 900 * 24 <= first < 1000 * 24:
            raise ValueError("m60_knock — первый ненулевой отсчёт должен быть в интервале [900, 1000) мс")
    peak = max(map(abs, pcm))
    rms = math.sqrt(sum(n*n for n in pcm) / len(pcm))
    if peak >= 32767 or rms < 180:
        raise ValueError(f"{line['key']} — перегруз или слишком тихо")
    return len(pcm) / 24, 20 * math.log10(peak / 32768), 20 * math.log10(rms / 32768)


def decode(path, line):
    if path.suffix.lower() == ".pcm":
        with path.open("rb") as src:
            return src.read(48 * line["limit_ms"] + 1)
    # Декодируем весь дубль, никогда не отрезаем конец слова под лимит.
    return subprocess.check_output(["ffmpeg", "-nostdin", "-v", "error", "-xerror",
        "-protocol_whitelist", "file", "-i", str(path), "-map", "0:a:0", "-ac", "1",
        "-ar", "24000", "-f", "s16le", "-"])


def register_take(checked, digest, item):
    # Повтор сцены ссылается на прежний ключ. Для нового ключа нужен отдельный дубль.
    prior = checked.setdefault(digest, item)
    if prior != item:
        raise ValueError(f"Совпадают записи {prior} и {item}")


def accept(part, group, folder, source=None, *, checked=None):
    expected = {r["key"]: r for r in group}
    if source:
        for entry in sorted(source.iterdir()):
            if entry.suffix.lower() not in (".wav", ".mp3", ".pcm", ".flac"):
                continue
            if entry.is_symlink() or not entry.is_file() or entry.stem not in expected:
                raise ValueError(f"Неизвестный файл {entry.name}")
            row = expected[entry.stem]
            data = decode(entry, row)
            inspect(data, row)
            folder.mkdir(parents=True, exist_ok=True)
            target = folder / (entry.stem + ".pcm")
            if target.is_symlink():
                raise ValueError(target)
            if target.exists() and target.read_bytes() == data:
                continue
            with target.open("xb") as output:
                output.write(data)
    if folder.exists():
        for path in folder.iterdir():
            archived = part == "47" and path.stem in ARCHIVE
            if (path.is_symlink() or not path.is_file() or path.suffix != ".pcm"
                    or (not archived and path.stem not in expected)):
                raise ValueError(f"Лишний файл {path.name}")
            if archived and checked is not None:
                # Семь записей №47 отсутствуют в листах, но их тоже нельзя выдать за новый дубль.
                digest = hashlib.sha256()
                with path.open("rb") as src:
                    for block in iter(lambda: src.read(65536), b""):
                        digest.update(block)
                register_take(checked, digest.digest(), f"47/{path.stem} (архив)")
    missing = []
    for key, row in expected.items():
        path = folder / (key + ".pcm")
        if not path.exists():
            missing.append(key)
            continue
        data = decode(path, row)
        duration, peak, rms = inspect(data, row)
        if checked is not None:
            register_take(checked, hashlib.sha256(data).digest(), f"{part}/{key} ({row['speaker']})")
        print(f"{key},{row['speaker']},{duration:.2f},{peak:.2f},{rms:.2f}")
    return missing


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    scope = parser.add_mutually_exclusive_group()
    scope.add_argument("--part", choices=(*PARTS, "37"))
    scope.add_argument("--through", choices=sorted(set(PARTS) - {"Keys"}),
                       help="Проверить «Два ключа» и главы с №41 до указанной включительно, без дополнительной съёмки №37")
    scope.add_argument("--check-duplicates", action="store_true",
                       help="Сверить PCM всего каталога, включая архив №47. Допускает неполную выдачу")
    parser.add_argument("--source", type=Path, help="Добавить WAV, MP3, FLAC или PCM для одной части без замены")
    parser.add_argument("--require-all", action="store_true", help="Ошибка при отсутствии хотя бы одной фразы")
    parser.add_argument("--voices", type=Path, default=VOICES, help="Каталог Voices в отдельной копии ветки записи")
    parser.add_argument("--pending", action="store_true", help="Вывести JSON только для недостающих ключей")
    args = parser.parse_args()
    if args.voices != VOICES and (not args.voices.is_dir() or args.voices.is_symlink()):
        parser.error("Нужен существующий каталог Voices")
    if args.pending and (args.source or args.require_all):
        parser.error("--pending несовместим с импортом и --require-all")
    if args.source and not args.part:
        parser.error("--source требует --part")
    # №37 доставляется независимо. Старые --through и --part работают и без нового листа.
    if args.part == "37":
        sections = {"37": reel37()}
    else:
        sections = schedule(include_reel=not (args.through or args.part))
    if args.part:
        sections = {args.part: sections[args.part]}
    elif args.through:
        sections = {part: group for part, group in sections.items()
                    if part == "Keys" or int(part) <= int(args.through)}
    missing = []
    checked = {} if args.require_all or args.check_duplicates else None
    with contextlib.redirect_stdout(None if args.pending else sys.stdout):
        print("key,speaker,duration_ms,peak_dbfs,rms_dbfs")
        for part, group in sections.items():
            missing.extend(accept(part, group, args.voices/part, args.source, checked=checked))
    rows = list(chain.from_iterable(sections.values()))
    if args.pending:
        keys = set(missing)
        print(json.dumps([row for row in rows if row["key"] in keys], ensure_ascii=False, indent=2))
    print("По ролям", dict(Counter(r["speaker"] for r in rows)), file=sys.stderr)
    print("Текст", sum(len(r["text"]) for r in rows), "символов. Получено",
          len(rows)-len(missing), "из", len(rows), file=sys.stderr)
    if args.require_all and missing:
        raise ValueError("Нет дублей " + ", ".join(missing))


if __name__ == "__main__":
    # Перенаправленный --pending читается как UTF-8, в том числе в Windows.
    sys.stdout.reconfigure(encoding="utf-8")
    try:
        main()
    except (ValueError, OSError, subprocess.CalledProcessError) as error:
        sys.exit(str(error))
