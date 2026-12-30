#!/usr/bin/env bash
# From unreal/. Linux, C++20, python3 and Pillow. No source files are changed.
set -euo pipefail
out=${1:?Usage: bash Tests/StorySheets.sh OUTPUT_DIRECTORY}
mkdir -p "$out"
# Include the shared UFS loader and the complete archive, projector and receipt entry points.
sed '/^#include/d' Source/Posadka35/PosadkaProjector.cpp > "$out/StoryLoader.inl"
read -ra flags <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Werror -Wall -Wextra -Wshadow -pedantic "${flags[@]}" -UNDEBUG \
    -I"$out" Tests/StorySheets.cpp -o "$out/sheets"
# Decode the exact bytes received by FImageUtils using one Pillow worker.
# Return actual dimensions and the base level RGBA payload, not a GPU estimate.
python3 -B - "$out/sheets" <<'PY' | tee "$out/sheets.csv"
from io import BytesIO
from subprocess import PIPE, Popen
import sys
from PIL import Image

with Popen([sys.argv[1]], stdin=PIPE, stdout=PIPE) as process:
    for line in process.stdout:
        if not line.startswith(b'jpeg '):
            sys.stdout.buffer.write(line)
            continue
        size = int(line.split()[1])
        data = process.stdout.read(size)
        assert len(data) == size
        try:
            with Image.open(BytesIO(data), formats=['JPEG']) as frame:
                frame.load()
                assert frame.mode == 'RGB'
                result = f'{frame.width} {frame.height} {len(frame.convert("RGBA").tobytes())}'
        except OSError:
            result = '0 0 0'
        process.stdin.write((result+'\n').encode('ascii'))
        process.stdin.flush()
    raise SystemExit(process.wait())
PY
