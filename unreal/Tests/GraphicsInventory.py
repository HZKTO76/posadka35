"""List shipped PNG sources and material rows before a visual revision. No UE or restore needed."""

import csv
import hashlib
import json
from pathlib import Path
import struct
import sys
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[1]
DATA = ROOT / "SourceData"
MAPS = ("base", "normal", "yardBase", "yardNormal", "mudBase", "mudNormal")


def png(source, name, data, links):
    if data[:16] != b"\x89PNG\r\n\x1a\n\x00\x00\x00\rIHDR":
        raise ValueError(f"{source}/{name}: bad PNG header")
    width, height = struct.unpack(">II", data[16:24])
    if not width or not height:
        raise ValueError(f"{source}/{name}: empty image")
    return "png", source, name, width, height, " ".join(links), hashlib.sha256(data).hexdigest()


def inventory():
    library = json.loads((DATA / "library.json").read_text(encoding="utf-8"))
    files = sorted(name for name in library if name.startswith(("textures-", "hero-")))
    for name in ["runtime-01.zip", *files]:
        path = DATA / name
        if hashlib.sha256(path.read_bytes()).hexdigest() != library[name]:
            raise ValueError(f"{name}: differs from library.json")
    with ZipFile(DATA / "runtime-01.zip") as archive:
        rows = json.loads(archive.read("materials.json"))
    uses = {}
    for index, row in enumerate(rows):
        refs = []
        for role in MAPS:
            name = row.get(role)
            if name:
                refs.append(f"{role}={name}")
                uses.setdefault(name, []).append(f"{index}.{role}")
        data = json.dumps(row, sort_keys=True, separators=(",", ":")).encode()
        yield "material", "materials.json", f"{index}.{row['type']}", "", "", " ".join(refs), hashlib.sha256(data).hexdigest()
    seen = set()
    for source in files:
        with ZipFile(DATA / source) as archive:
            for name in sorted(archive.namelist()):
                if not name.lower().endswith(".png"):
                    continue
                links = []
                if source.startswith("textures-"):
                    key = Path(name).stem
                    if key in seen:
                        raise ValueError(f"duplicate texture {key}")
                    seen.add(key)
                    links = uses.get(key, [])
                yield png(source, name, archive.read(name), links)
    missing = uses.keys() - seen
    if missing:
        raise ValueError(f"missing texture sources: {sorted(missing)}")
    workshop = ROOT / "Content/Python/Workshop"
    for path in sorted(workshop.rglob("*.png")):
        yield png("Workshop", path.relative_to(workshop).as_posix(), path.read_bytes(), [])


if __name__ == "__main__":
    entries = list(inventory())
    writer = csv.writer(sys.stdout, lineterminator="\n")
    writer.writerow(("kind", "source", "entry", "width", "height", "material_links", "sha256"))
    writer.writerows(entries)
