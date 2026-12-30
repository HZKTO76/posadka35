"""Studio review of scene 13. Uses actual P35H, P35W, P35M, C++ shots and lights.
From unreal/ with bpy 4.3, after building Tests/RowFrame.cpp
  python -B Tests/RowView.py DATA UTUG OUT WEAR --export /tmp/RowFrame
One pair of skinned streams on disk, reused by the next shot.
"""
import argparse
import csv
from math import radians, tan
from pathlib import Path
import sys
import subprocess
from tempfile import TemporaryDirectory

import bpy

sys.path.insert(0, str(Path(__file__).resolve().parent))
from FirstView import Outfit, studio, op, point, Reader


def capture(args, name, at, pick, refusal, hit):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    folder = args.frames
    subprocess.run([args.export.resolve(), args.data, args.utug, folder, args.wear,
                    str(pick), str(refusal), str(hit), str(at)], check=True)
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.render.resolution_x, scene.render.resolution_y = args.width, 2*round(args.width/(2*2.39))
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = 'JPEG'
    scene.render.image_settings.quality = 90
    scene.render.image_settings.color_mode = 'RGB'
    scene.render.threads_mode = 'FIXED'
    scene.render.threads = args.threads
    scene.cycles.seed = 35
    scene.cycles.samples, scene.cycles.max_bounces = args.samples, 4
    scene.cycles.use_denoising = not args.no_denoise
    scene.cycles.sample_clamp_indirect = 4
    scene.view_settings.view_transform = 'AgX'
    scene.view_settings.look = 'AgX - Medium High Contrast'
    scene.world = bpy.data.worlds.new('Stage')
    scene.world.color = (.024, .032, .05)
    scene.camera = op('Camera', bpy.data.cameras.new('Stage'))
    scene.camera.data.sensor_fit = 'HORIZONTAL'
    scene.camera.data.clip_start = .1
    with (folder/'lights.csv').open() as f:
        for row in csv.reader(f):
            values = list(map(float, row))
            lumens, w, h, radius, red, green, blue, shadow = values[6:]
            light = bpy.data.lights.new('Stage', 'AREA')
            light.shape = 'RECTANGLE'
            light.size, light.size_y = w*.01, h*.01
            light.color, light.energy = (red, green, blue), lumens*.049
            light.use_shadow = bool(shadow)
            light.use_custom_distance, light.cutoff_distance = True, radius*.01
            studio.aim(op(light.name, light), point(values[:3]), point(values[3:6]))
    reader = Reader(args.data)
    for item in ['stage', 'mic']:
        reader.place(str(folder/item), (0., 0., 0.))
    with (folder/'shots.csv').open() as f:
        _, cut, *coords = list(csv.reader(f))[1]
    xyz = list(map(float, coords))
    studio.aim(scene.camera, point(xyz[:3]), point(xyz[3:6]))
    lens = scene.camera.data
    lens.lens = 18/tan(radians(xyz[6]/2))
    lens.dof.use_dof = True
    lens.dof.focus_distance = (point(xyz[:3])-point(xyz[3:6])).length
    lens.dof.aperture_fstop = 6.3 if int(cut) in (0, 2, 4) else 3.6
    for actor in ('hero', 'utug'):
        studio.actor(Outfit(args, actor), folder/(actor+'.bin'), actor)
    scene.render.filepath = str((args.out/(name+'.jpg')).resolve())
    bpy.ops.render.render(write_still=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ('data', 'utug', 'out', 'wear'):
        parser.add_argument(key, type=Path)
    parser.add_argument('--export', type=Path, required=True)
    parser.add_argument('--threads', type=int, default=4)
    parser.add_argument('--width', type=int, default=896)
    parser.add_argument('--samples', type=int, default=12)
    parser.add_argument('--no-denoise', action='store_true')
    parser.add_argument('--sequence', action='store_true')
    parser.add_argument('--shot', nargs=5, metavar=('NAME', 'SECONDS', 'PICK', 'REFUSAL', 'HIT'))
    options = parser.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else sys.argv[1:])
    options.out.mkdir(exist_ok=True, parents=True)
    with TemporaryDirectory(dir=options.out) as root:
        options.frames = Path(root).resolve()
        if options.sequence:
            for i in range(144):
                capture(options, f'{i:04d}', i/12, 1, 0, int(i >= 76))
        elif options.shot:
            capture(options, *options.shot)
        else:
            capture(options, 'Pass', 7.27, 1, 0, 1)
            capture(options, 'Reply', 8.9, 1, 0, 1)
            capture(options, 'Refusal', 8.9, 1, 1, 0)
