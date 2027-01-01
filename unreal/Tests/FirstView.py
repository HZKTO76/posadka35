"""Cycles QA of the in-game P35M/P35H streams. Run with bpy 4.3 from unreal/.
The UE light coordinates and lens are unchanged. Materials and exposure are
the same offline approximation as in the workshop and passenger checks.
"""
import argparse
import csv
from math import radians, tan
from pathlib import Path
import sys
import subprocess
from tempfile import TemporaryDirectory

import bpy
from mathutils import Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))
from DuoPoseView import studio
from WardrobeView import Costume
from preview import Reader, op, point
from garage_materials import decorate


class Outfit(Costume):
    """Read the packaged data layout without modifying the original bodies."""
    def __init__(self, args, role, frame=None):
        self.data = args.data if role == 'hero' else args.utug
        self.role = role
        self.slot = int(((frame or args.frames)/(role+'.slot')).read_text())
        self.folder = args.wear/'wardrobe'/f'{role}_{self.slot}'
        self.wear = args.wear/'runtime/wardrobe'/f'{role}_{self.slot}.wear'


def export_frame(args, folder, name):
    mode = ['--cafe', *args.cafe_shot] if args.cafe else ['--encore']
    subprocess.run([str(args.encore_motion.resolve()), str(args.data), str(args.utug),
                    str(folder), str(args.wear), *mode, name], check=True)
    with (folder/'shots.csv').open() as f:
        return list(csv.reader(f))[1]


def stream(args, dest):
    # Keep only a single exported pose on disk. A full uncompressed
    # double cast with trim takes over 3 GB for a 16-second take.
    for frame in range((10 if args.cafe else 16)*args.fps):
        if (dest/f'{frame:04d}.png').is_file():
            continue
        name = f'{(frame+.5)/args.fps:09.6f}'
        if args.only and name not in args.only:
            continue
        with TemporaryDirectory(dir=dest) as job:
            yield Path(job), export_frame(args, Path(job), name), dest/f'{frame:04d}.png'


def export_stills(folder):
    with (folder/'shots.csv').open() as f:
        for row in list(csv.reader(f))[1:]:
            yield folder, row, folder/(row[0]+'.png')


def load_stage(args, scene, folder):
    with (folder/'lights.csv').open() as f:
        rows = csv.reader(f)
        offset = Vector(point(tuple(map(float, next(rows)))))
        for row in rows:
            values = list(map(float, row))
            lumens, w, h, radius, red, green, blue, shadow = values[6:]
            source = bpy.data.lights.new('Bay', 'AREA')
            source.shape = 'RECTANGLE'
            source.size, source.size_y = w*.01, h*.01
            source.color, source.energy = (red, green, blue), lumens*.049
            source.use_shadow = bool(shadow)
            source.use_custom_distance, source.cutoff_distance = True, radius*.01
            studio.aim(op(source.name, source), point(values[:3])-offset, point(values[3:6])-offset)
    if not args.cafe:
        room = Reader(args.data)
        room.place(str(args.garage.resolve().with_suffix('')), -offset)
        decorate(room, Path('Content/Python/Workshop').resolve())
    furniture = Reader(args.data)
    furniture.place(str(folder/'chairs'), (0., 0., 0.))
    return offset


def render(args):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.render.threads_mode = 'FIXED'
    scene.render.threads = args.threads
    scene.render.resolution_x, scene.render.resolution_y = args.width, args.width*9//16
    scene.render.resolution_percentage = 100
    scene.render.use_persistent_data = True
    if args.scope:
        scene.render.resolution_y = 2*round(args.width/(2*2.39))
    scene.render.image_settings.file_format = 'PNG'
    scene.render.image_settings.color_mode = 'RGB'
    scene.cycles.seed = 35
    scene.cycles.samples = args.samples
    scene.cycles.max_bounces = 2 if args.encore_motion else 4
    scene.cycles.transparent_max_bounces = 10
    scene.cycles.use_denoising = True
    scene.cycles.sample_clamp_indirect = 4
    scene.view_settings.view_transform = 'AgX'
    scene.view_settings.look = 'AgX - Medium High Contrast'
    scene.world = bpy.data.worlds.new('Garage')
    scene.world.color = (.024, .032, .05)
    scene.camera = op('Camera', bpy.data.cameras.new('First take'))
    scene.camera.data.sensor_fit = 'HORIZONTAL'
    scene.camera.data.clip_start = .1
    folder = args.frames.resolve()
    if args.encore_motion:
        folder.mkdir(parents=True, exist_ok=True)
        with TemporaryDirectory(dir=folder) as job:
            export_frame(args, Path(job), '0.0')
            offset = load_stage(args, scene, Path(job))
    else:
        offset = load_stage(args, scene, folder)
    fixed = set(scene.objects)
    jobs = stream(args, folder) if args.encore_motion else export_stills(folder)
    for folder, (name, cut, *lens), output in jobs:
        if args.only and name not in args.only:
            continue
        xyz = list(map(float, lens))
        studio.aim(scene.camera, point(xyz[:3]), point(xyz[3:6]))
        scene.camera.data.lens = 18/tan(radians(xyz[6]/2))
        lens = scene.camera.data
        lens.dof.use_dof = True
        lens.dof.focus_distance = (point(xyz[:3])-point(xyz[3:6])).length
        lens.dof.aperture_fstop = 6.3 if int(cut) in ((2, 4) if args.cafe else (3, 6)) else 3.6
        if not args.cafe or (folder/(name+'-transport.p35')).is_file():
            Reader(args.data).place(str(folder/(name+'-transport')), (0., 0., 0.))
        # Also read the preceding version's exported controls without a key.
        if (folder/(name+'-bell.p35')).is_file():
            Reader(args.data).place(str(folder/(name+'-bell')), (0., 0., 0.))
        elif (folder/(name+'-key.p35')).is_file():
            Reader(args.data).place(str(folder/(name+'-key')), (0., 0., 0.))
        for actor in ('hero', 'utug'):
            if args.cafe and (actor == 'hero') != (int(cut) >= 4):
                continue
            studio.actor(Outfit(args, actor, folder), folder/(name+'-'+actor+'.bin'), actor)
        scene.render.filepath = str(output)
        bpy.ops.render.render(write_still=True)
        for item in set(scene.objects)-fixed:
            bpy.data.objects.remove(item, do_unlink=True)
        bpy.data.orphans_purge(do_recursive=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ('data', 'utug', 'garage', 'frames', 'wear'):
        parser.add_argument(key, type=Path)
    parser.add_argument('--width', type=int, default=960)
    parser.add_argument('--samples', type=int, default=14)
    parser.add_argument('--threads', type=int, default=4)
    parser.add_argument('--cafe', action='store_true', help='Use the street counter and one performer per shot')
    parser.add_argument('--scope', action='store_true')
    parser.add_argument('--only', nargs='+')
    parser.add_argument('--cafe-shot', nargs=3, default=['0', '0', '1'], metavar=('RETURN', 'PAID', 'PICK'))
    parser.add_argument('--encore-motion', '--motion', type=Path, help='Path to FirstFrame executable, use a fresh folder')
    parser.add_argument('--fps', type=int, default=15)
    render(parser.parse_args())
