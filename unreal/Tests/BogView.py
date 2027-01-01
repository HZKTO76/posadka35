"""№93. Эпилог у башни. Камера, сетки, свет и экран из C++, Blender 4.3 вне UE."""
import argparse
import math
from pathlib import Path
import subprocess

import bpy
from RiverView import render
from preview import op, point
from ClashView import transform


def main(args):
    folder = args.out / 'scene'
    folder.mkdir(parents=True, exist_ok=True)

    tape = args.plan >= 49
    name = 'TapeExport' if tape else 'BogExport'
    prefix = 'tape' if tape else 'bog'

    def export(tick):
        return subprocess.check_output([args.out / name, folder, str(args.plan), str(tick)], text=True)

    count = int(export(-1))
    files = [folder / f'part{i}.p35' for i in range(count)]
    props = render(args.data, None, files, samples=args.samples, threads=4)
    scene = bpy.context.scene
    for obj in scene.objects:
        if obj.name == 'Backdrop' or obj.type == 'LIGHT':
            obj.hide_render = True
    scene.render.resolution_x, scene.render.resolution_y = args.width, 2*round(args.width/4.78)
    scene.render.use_persistent_data = True
    scene.camera.data.clip_start, scene.camera.data.clip_end = .10, 450
    lights = []
    for tick in args.ticks:
        rows = [list(map(float, line.split())) for line in export(tick).splitlines()]
        x, y, z, u, v, w, fov, cut = rows[0]
        scene.camera.data.lens = 18/math.tan(math.radians(fov*.5))
        scene.camera.location = point((x, y, z))
        scene.camera.rotation_euler = (point((u, v, w))-scene.camera.location).to_track_quat('-Z', 'Y').to_euler()
        for item, row in zip(props, rows[1:1+count], strict=True):
            item.hide_render = not row[6]
            if row[6]:
                item.matrix_world = transform(row)
        if not lights:
            lights = [op('Practical', bpy.data.lights.new('Lamp', 'POINT')) for _ in rows[1+count:]]
        for lamp, values in zip(lights, rows[1+count:], strict=True):
            lamp.location = point(values[:3])
            lamp.data.energy, lamp.data.color, lamp.data.shadow_soft_size = values[6]/9., values[3:6], .07
        scene.render.filepath = str((folder/f'{prefix}{args.plan}-{tick}.jpg').resolve())
        bpy.ops.render.render(write_still=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ('data', 'out'):
        parser.add_argument(key, type=Path)
    parser.add_argument('--samples', type=int, default=5)
    parser.add_argument('--width', type=int, default=672)
    parser.add_argument('--plan', type=int, default=44, choices=(*range(41, 45), 49, 50, 51))
    parser.add_argument('ticks', nargs='+', type=int, help='1/120 s')
    main(parser.parse_args())
