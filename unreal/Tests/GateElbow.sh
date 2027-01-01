#!/usr/bin/env bash
# Из unreal/. Нужны P35G/P35H, P35W и текстуры одежды, bpy 4.3, ImageMagick, DejaVu Sans.
set -euo pipefail
out=${1:?bash Tests/GateElbow.sh out [PosadkaData [UtugData [WardrobeData]]]}
data=${2:-Content/PosadkaData}
utug=${3:-$data}
wear=${4:-$data}
export PYTHONPATH="../tools/unreal:Content/Python:Tests:${PYTHONPATH:-}"
export PYTHONDONTWRITEBYTECODE=1
mkdir -p "$out"
for version in before after; do
    src=Source/Posadka35
    dst="$out/$version"
    mkdir -p "$dst/Tests" "$dst/$src"
    if [[ $version == before ]]; then
        git show "12b48b8a13bbb73df7043f8972f870194a72b692:unreal/$src/PosadkaGatePose.h" > "$dst/$src/PosadkaGatePose.h"
    else
        cp "$src/PosadkaGatePose.h" "$dst/$src/"
    fi
    # Экспорт тех же актёров. В студии декорации двора не используются.
    sed '/^    WriteMesh(Out.*yard.p35/d' Tests/GateFrame.cpp > "$dst/Tests/GateFrame.cpp"
    "${CXX:-c++}" -std=c++20 -pipe -O1 -ITests -I"$src" "$dst/Tests/GateFrame.cpp" -o "$dst/GateFrame"
    "${P35_BPY:-python3}" - "$dst" "$data" "$utug" "$wear" <<'PY'
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import math
import subprocess
import sys

import bpy
from FirstView import Outfit, studio

dest, data, utug, wear = map(Path, sys.argv[1:5])
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.render.engine = 'CYCLES'
scene.render.resolution_x, scene.render.resolution_y = 736, 412
scene.render.resolution_percentage = 100
scene.render.threads_mode = 'FIXED'
scene.render.threads = 3
scene.render.image_settings.file_format = 'PNG'
scene.render.image_settings.color_mode = 'RGB'
scene.cycles.seed, scene.cycles.samples = 35, 14
scene.cycles.max_bounces = 4
scene.cycles.use_denoising = True
scene.cycles.sample_clamp_indirect = 4
scene.view_settings.view_transform = 'AgX'
scene.view_settings.look = 'AgX - Medium High Contrast'
studio.LIGHTS = [((y, -x, z), power, tint, size)
                 for (x, y, z), power, tint, size in studio.LIGHTS]
studio.studio()
scene.objects['Backdrop'].rotation_euler.z = -math.pi/2
studio.aim(scene.camera, (0., -3.15, 1.07), (0., 0., 1.39))
scene.camera.data.lens = 58.
with TemporaryDirectory(dir=dest) as temporary:
    frames = Path(temporary)
    subprocess.run([dest/'GateFrame', data, utug, frames, wear, '0', '0', '1', '4.60'], check=True)
    args = SimpleNamespace(frames=frames, data=data, utug=utug, wear=wear)
    for role in ('hero', 'utug'):
        studio.actor(Outfit(args, role), frames/f'4.60-{role}.bin', role)
    scene.render.filepath = str((dest/'pose.png').resolve())
    bpy.ops.render.render(write_still=True)
PY
done
convert "$out/before/pose.png" "$out/after/pose.png" +append +repage -background '#101922' \
    -gravity north -splice 0x60 -gravity south -splice 0x50 -fill '#101922' -draw 'rectangle 734,60 737,471' \
    -gravity northwest -font DejaVu-Sans-Bold -pointsize 25 -fill '#ffd293' \
    -annotate +20+14 '№ 8   /   Столько зим' -gravity northeast -font DejaVu-Sans \
    -pointsize 21 -fill '#c3d2db' -annotate +20+16 'Касание кулаков   ·   4,60 с   ·   Blender 4.3 Cycles вне UE' \
    -gravity southwest -font DejaVu-Sans-Bold -pointsize 23 -fill '#eef3f5' \
    -annotate +20+12 'До' -annotate +756+12 'После' -gravity southeast -font DejaVu-Sans \
    -pointsize 18 -fill '#c3d2db' -annotate +20+12 'GateFrame   ·   P35H / P35G' \
    -sampling-factor 4:2:0 -quality 85 "$out/Gate.jpg"
