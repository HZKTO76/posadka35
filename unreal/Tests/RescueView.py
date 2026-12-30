"""Cycles review of the real 12–16 second console shot. See Docs/Handoff/StoryReturn.md."""
from argparse import ArgumentParser
from pathlib import Path
import csv
import math
import subprocess
import sys
from tempfile import TemporaryDirectory

import bpy

sys.path.insert(0, str(Path(__file__).resolve().parent))
from CarryView import actor, aim, _stage, ASSETS
from preview import Reader, point, op


def main(args):
    args.out.mkdir(parents=True, exist_ok=True)
    rig = args.cast/'runtime/kasper.rig'
    with TemporaryDirectory(dir=args.out) as job:
        folder = Path(job)
        (folder/'runtime').mkdir()
        (folder/'hero').mkdir()
        _stage(rig, folder/'runtime/hero.rig')
        for key in ASSETS:
            _stage(args.cast/f'kasper/{key}.png', folder/f'hero/{key}.png')
        schedule = [(12.15, 0), (12.34, 1), (13.14, 1), (13.66, 1), (15.25, 1)]
        if args.fps:
            schedule = [(12+(i+.5)/args.fps, 1) for i in range(args.fps*4)]
        first = True
        for i, (time, called) in enumerate(schedule):
            output = args.out/(f'{i:04d}.png' if args.fps else f'{time:.2f}.png')
            if output.exists():
                continue
            subprocess.run([args.frame.resolve(), rig, folder, str(time), str(called)], check=True)
            with (folder/'camera.csv').open() as data:
                lens, *lights = [list(map(float, row)) for row in csv.reader(data)]
            if first:
                first = False
                bpy.ops.wm.read_factory_settings(use_empty=True)
                scene = bpy.context.scene
                scene.render.engine = 'CYCLES'
                scene.render.threads_mode = 'FIXED'
                scene.render.threads = args.threads
                scene.render.resolution_x = args.width
                scene.render.resolution_y = 2*round(args.width/(2*2.39))
                scene.render.resolution_percentage = 100
                scene.render.use_persistent_data = True
                scene.render.image_settings.file_format = 'PNG'
                scene.render.image_settings.color_mode = 'RGB'
                scene.cycles.seed = 41
                scene.cycles.samples = args.samples
                scene.cycles.max_bounces = 3
                scene.cycles.transparent_max_bounces = 10
                scene.cycles.use_denoising = True
                scene.view_settings.look = 'AgX - Medium High Contrast'
                scene.world = bpy.data.worlds.new('Stage')
                scene.world.color = (.021, .025, .044)
                scene.camera = op('Camera', bpy.data.cameras.new('Mixer'))
                scene.camera.data.sensor_fit = 'HORIZONTAL'
                scene.camera.data.clip_start = .1
                for row in lights:
                    energy, w, h, reach, red, green, blue, shadow = row[6:]
                    source = bpy.data.lights.new('Wing', 'AREA')
                    source.shape = 'RECTANGLE'
                    source.size, source.size_y = w*.01, h*.01
                    source.color, source.energy = (red, green, blue), energy*.049
                    source.use_shadow = bool(shadow)
                    source.use_custom_distance, source.cutoff_distance = True, reach*.01
                    aim(op(source.name, source), point(row[:3]), point(row[3:6]))
                reader = Reader(args.data)
                reader.place(str(folder.resolve()/'wings'), (0., 0., 0.))
                reader.place(str(folder.resolve()/'desk'), point(lens[6:9]))
                keep = set(scene.objects)
            aim(scene.camera, point(lens[:3]), point(lens[3:6]))
            cam = scene.camera.data
            cam.lens = 18/math.tan(math.radians(lens[9]/2))
            cam.dof.use_dof = True
            cam.dof.focus_distance = (point(lens[:3])-point(lens[3:6])).length
            cam.dof.aperture_fstop = 8. if lens[10] == 1 else 4.
            Reader(args.data).place(str(folder.resolve()/'slide'), point(lens[6:9]))
            actor(folder, folder/'kasper.bin', 'kasper')
            scene.render.filepath = str(output.resolve())
            bpy.ops.render.render(write_still=True)
            for item in set(scene.objects)-keep:
                bpy.data.objects.remove(item, do_unlink=True)
            bpy.data.orphans_purge(do_recursive=True)


if __name__ == '__main__':
    command = ArgumentParser(description=__doc__)
    for arg in ('data', 'cast', 'frame', 'out'):
        command.add_argument(arg, type=Path)
    command.add_argument('--threads', type=int, default=4)
    command.add_argument('--width', type=int, default=960)
    command.add_argument('--samples', type=int, default=16)
    command.add_argument('--fps', type=int, default=0)
    main(command.parse_args())
