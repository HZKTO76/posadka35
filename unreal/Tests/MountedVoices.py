"""Rebuild the compiled package check only after accepting a new recording delivery."""
import argparse
from contextlib import redirect_stdout
from pathlib import Path
import zlib

import VoiceDelivery as delivery


def build(voices):
    rows = []
    checked = {}
    sections = delivery.schedule(include_reel=False)
    for scene, lines in sections.items():
        if scene != "Keys" and int(scene) > 63:
            continue
        folder = voices / scene
        with redirect_stdout(None):
            missing = delivery.accept(scene, lines, folder, checked=checked)
        if missing:
            raise ValueError(f"{scene}: missing {missing}")
        for line in lines:
            name = f"{scene}/{line['key']}.pcm"
            data = (voices / name).read_bytes()
            rows.append(f'    {{"{name}", {len(data)}, 0x{zlib.adler32(data):08x}u}},\n')
    if len(rows) != 653:
        raise ValueError(f"Expected 653 accepted takes, found {len(rows)}")
    return "// Tests/MountedVoices.py --write. Relative path, PCM bytes, Adler-32.\n" + "".join(sorted(rows))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--voices", type=Path, default=delivery.VOICES)
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    target = delivery.BASE / "Source/Posadka35/PosadkaMountedVoices.inl"
    result = build(args.voices)
    if args.write:
        target.write_text(result, encoding="utf-8", newline="\n")
    elif target.read_text(encoding="utf-8") != result:
        raise SystemExit("Voice index differs from the accepted PCM or dialogue sheets")
    print("653 required takes verified against the dialogue sheets and PCM")
