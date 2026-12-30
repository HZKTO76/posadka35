"""QA of scene 8. Run inside Blender 4.3, from unreal/, after GateFrame.
blender -b -t 3 -P Tests/GateView.py -- DATA UTUG OUT WEAR --samples 10
The camera, lights and two P35H poses come from C++. Materials are offline
approximations and the output is not a UE screenshot.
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
from FirstView import Outfit, studio, op, point, Reader, export_stills


def capture(args, folder, at):
    late, lie, hit = args.take
    subprocess.run([args.export.resolve(), args.data, args.utug, folder, args.wear,
                    str(late), str(lie), str(int(hit and at >= 3.25)), f'{at:.6f}'], check=True)
    with (folder/'shots.csv').open() as f:
        return list(csv.reader(f))[1]


def sequence(args, folder):
    # Reuse one pair of skin streams. Use centre-of-frame sampling at each cut.
    with (folder/'timeline.csv').open('w', newline='') as f:
        writer = csv.writer(f, lineterminator='\n')
        writer.writerow(('t', 'cut', 'x', 'y', 'z', 'ax', 'ay', 'az', 'fov'))
        for i in range(10*args.fps):
            with TemporaryDirectory(dir=folder) as scratch:
                frame = capture(args, Path(scratch), (i+.5)/args.fps)
                writer.writerow(frame)
                yield Path(scratch), frame, folder/f'{i:04d}.png'


def render(args):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.threads_mode = 'FIXED'
    scene.render.threads = args.threads
    scene.render.engine = 'CYCLES'
    scene.render.resolution_x, scene.render.resolution_y = args.width, 2*round(args.width/(2*2.39))
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = 'PNG'
    scene.render.image_settings.color_mode = 'RGB'
    scene.cycles.seed = 35
    scene.cycles.samples, scene.cycles.max_bounces = args.samples, 4
    scene.cycles.use_denoising = not args.no_denoise
    scene.cycles.sample_clamp_indirect = 4
    scene.view_settings.view_transform = 'AgX'
    scene.view_settings.look = 'AgX - Medium High Contrast'
    scene.world = bpy.data.worlds.new('Gate')
    scene.world.color = (.024, .032, .05)
    scene.camera = op('Camera', bpy.data.cameras.new('Gate'))
    scene.camera.data.sensor_fit = 'HORIZONTAL'
    scene.camera.data.clip_start = .1
    folder = args.frames.resolve()
    if args.export:
        folder.mkdir(parents=True, exist_ok=True)
        capture(args, folder, 0.)
    with (folder/'lights.csv').open() as f:
        for row in csv.reader(f):
            values = list(map(float, row))
            lumens, w, h, radius, red, green, blue, shadow = values[6:]
            light = bpy.data.lights.new('Gate', 'AREA')
            light.shape = 'RECTANGLE'
            light.size, light.size_y = w*.01, h*.01
            light.color, light.energy = (red, green, blue), lumens*.049
            light.use_shadow = bool(shadow)
            light.use_custom_distance, light.cutoff_distance = True, radius*.01
            studio.aim(op(light.name, light), point(values[:3]), point(values[3:6]))
    Reader(args.data).place(str(folder/'yard'), (0., 0., 0.))
    fixed = set(scene.objects)
    for folder, (name, cut, *lens), output in (sequence(args, folder) if args.export else export_stills(folder)):
        xyz = list(map(float, lens))
        studio.aim(scene.camera, point(xyz[:3]), point(xyz[3:6]))
        lens = scene.camera.data
        lens.lens = 18/tan(radians(xyz[6]/2))
        lens.dof.use_dof = True
        lens.dof.focus_distance = (point(xyz[:3])-point(xyz[3:6])).length
        lens.dof.aperture_fstop = 6.3 if int(cut) in (0, 1, 2, 5) else 3.6
        for actor in ('hero', 'utug'):
            studio.actor(Outfit(args, actor), folder/(name+'-'+actor+'.bin'), actor)
        scene.render.filepath = str(output)
        bpy.ops.render.render(write_still=True)
        for obj in set(scene.objects)-fixed:
            bpy.data.objects.remove(obj, do_unlink=True)
        bpy.data.orphans_purge(do_recursive=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ('data', 'utug', 'frames', 'wear'):
        parser.add_argument(key, type=Path)
    parser.add_argument('--export', type=Path, help='GateFrame executable for a movie')
    parser.add_argument('--take', nargs=3, type=int, choices=(0,1), default=(0,1,1), metavar=('LATE','LIE','HIT'))
    parser.add_argument('--fps', type=int, choices=range(1,61), default=12)
    parser.add_argument('--threads', type=int, default=4)
    parser.add_argument('--width', type=int, default=960)
    parser.add_argument('--samples', type=int, default=14)
    parser.add_argument('--no-denoise', action='store_true')
    render(parser.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else sys.argv[1:]))
