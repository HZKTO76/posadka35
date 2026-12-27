"""Pack or verify the Windows editor's input library, independent of the web client."""

import argparse
from collections import defaultdict
import hashlib
import json
from pathlib import Path
import re
import zipfile

PROJECT = Path(__file__).resolve().parents[2] / "unreal"
SOURCE = PROJECT / "Content" / "PosadkaData"
OUT = PROJECT / "SourceData"
MANIFEST = OUT / "library.json"
LIMIT = 40 * 1024**2


def group(path):
    if path.parent.name == "meshes":
        prefix = path.name.split("_")[0]
        return prefix if prefix in ("detail", "city", "mod") else "vehicles"
    return path.parts[0] if len(path.parts) > 1 else "runtime"


def library():
    files = {}
    for p in sorted(SOURCE.rglob("*")):
        if p.is_symlink():
            raise ValueError(p)
        if p.is_file() and p != SOURCE / ".source-library":
            name = p.relative_to(SOURCE)
            if not re.fullmatch(r"[A-Za-z0-9_/.-]+", name.as_posix()) or p.stat().st_size == 0:
                raise ValueError(name)
            files[name.as_posix()] = p
    if not {"runtime/world.json", "materials.json", "stats.json", "osm.json"} <= files.keys():
        raise ValueError("Missing export. Run the UE scene exporter first.")
    return files


def pack(files):
    groups = defaultdict(list)
    for name, p in files.items():
        groups[group(Path(name))].append((name, p))
    OUT.mkdir(exist_ok=True)
    manifest = {}
    for category, items in sorted(groups.items()):
        offset = 0
        index = 0
        while offset < len(items):
            index += 1
            target = OUT / f"{category}-{index:02d}.zip"
            with zipfile.ZipFile(target, "w") as archive:
                while offset < len(items):
                    name, p = items[offset]
                    # Fixed timestamps keep unaffected archives byte-identical.
                    info = zipfile.ZipInfo(name)
                    info.create_system = 3
                    info.external_attr = 0o100644 << 16
                    archive.writestr(info, p.read_bytes(), zipfile.ZIP_DEFLATED, 6)
                    offset += 1
                    if archive.fp.tell() >= LIMIT:
                        break
            if target.stat().st_size >= 50 * 1024**2:
                raise ValueError(f"Reduce group size for {target.name}")
            manifest[target.name] = hashlib.sha256(target.read_bytes()).hexdigest()
            print(target.name, target.stat().st_size, flush=True)
    MANIFEST.write_text(json.dumps(manifest, indent=2) + "\n", encoding="ascii")


def verify(files):
    manifest = json.loads(MANIFEST.read_text(encoding="ascii"))
    seen = set()
    for filename, digest in manifest.items():
        path = OUT / filename
        if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
            raise ValueError(filename)
        with zipfile.ZipFile(path) as archive:
            for entry in archive.infolist():
                name = entry.filename
                if name in seen or name not in files or archive.read(entry) != files[name].read_bytes():
                    raise ValueError(name)
                seen.add(name)
    if seen != files.keys():
        raise ValueError(sorted(files.keys() - seen))
    print(f"Verified {len(seen)} files in {len(manifest)} archives.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--pack", action="store_true", help="rebuild archives before validation")
    args = parser.parse_args()
    sources = library()
    if args.pack:
        pack(sources)
    verify(sources)
