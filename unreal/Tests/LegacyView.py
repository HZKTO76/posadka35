"""№93. Кадры C++ на штатной сетке Читырки. Внешняя сверка Blender, без UE."""
import argparse
import math
from pathlib import Path

import bpy
from ClashView import transform
from RiverView import render
from TwoYearsCar import place
from preview import op, point


def main(args):
    folder = args.out / 'scene'
    rows = [list(map(float, s.split())) for s in (folder/'take.txt').read_text().splitlines()]
    assert len(rows) == 721*22
    props = render(args.data, None, [folder/f'part{i}.p35' for i in range(5)], samples=args.samples)
    car = place(args.data, args.out/'car', rows[6:15])
    scene = bpy.context.scene
    for obj in scene.objects:
        if obj.name == 'Backdrop' or obj.type == 'LIGHT':
            obj.hide_render = True
    scene.render.resolution_x, scene.render.resolution_y = args.width, 2*round(args.width/4.78)
    scene.render.use_persistent_data = True
    scene.camera.data.clip_start, scene.camera.data.clip_end = .10, 450
    lights = [op('Practical', bpy.data.lights.new('Lamp', 'POINT')) for _ in range(7)]
    for tick in args.ticks or range(0, 720, 5):
        frame = rows[tick*22:(tick+1)*22]
        camera = rows[args.lens*22] if args.lens is not None else frame[0]
        scene.camera.data.lens = 18/math.tan(math.radians(camera[6]*.5))
        scene.camera.location = point(camera[:3])
        scene.camera.rotation_euler = (point(camera[3:6])-scene.camera.location).to_track_quat('-Z', 'Y').to_euler()
        for item, pose in zip(props, frame[1:6], strict=True):
            item.matrix_world = transform(pose)
        for item, pose in zip(car, frame[6:15], strict=True):
            item.location = point(pose[:3])
        for lamp, values in zip(lights, frame[15:], strict=True):
            lamp.location = point(values[:3])
            lamp.data.energy, lamp.data.color, lamp.data.shadow_soft_size = values[6]/9., values[3:6], .07
        prefix = 'take' if args.lens is None else 'still'
        scene.render.filepath = str((folder/f'{prefix}{tick:03}.jpg').resolve())
        bpy.ops.render.render(write_still=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('data', type=Path)
    parser.add_argument('out', type=Path)
    parser.add_argument('--samples', type=int, default=5)
    parser.add_argument('--width', type=int, default=480)
    parser.add_argument('--lens', type=int, help='Один и тот же ракурс для сравнения фаз')
    parser.add_argument('ticks', nargs='*', type=int)
    main(parser.parse_intermixed_args())
