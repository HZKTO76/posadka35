"""№93. Последствия выбора на мосту и при распаде дуэта. C++ и игровые риги, Blender 4.3 вне UE."""
import argparse
import math
from pathlib import Path
import subprocess

import bpy
import numpy as np
from hero_preview import AXIS, LAYERS
from DuoPoseView import Source, studio
from RiverView import render
from preview import op, point
from ClashView import transform
from mathutils import Matrix


def main(args):
    folder = args.out / 'scene'
    folder.mkdir(parents=True, exist_ok=True)

    def export(tick):
        return subprocess.check_output([args.exporter or args.out / 'WaveExport', args.data, args.utug, folder,
                                        str(args.plan), str(tick), str(args.beat), args.shore or ("years" if args.years else str(int(args.tower)))], text=True)

    export(-1)
    count = 11 if args.shore else 2 if args.years else 4 if args.plan >= 8 else 10
    files = [folder / f'part{i}.p35' for i in range(count)]
    props = render(args.data, None, files, samples=args.samples, threads=4)
    if args.years:
        from TwoYearsCar import place
        marks = [list(map(float, row.split())) for row in (folder/'marks.txt').read_text().splitlines()]
        place(args.data, args.out/'car', marks)
    scene = bpy.context.scene
    for obj in scene.objects:
        if obj.name == 'Backdrop' or obj.type == 'LIGHT':
            obj.hide_render = True
    scene.render.resolution_x, scene.render.resolution_y = args.width, 2*round(args.width/4.78)
    scene.render.use_persistent_data = True
    scene.camera.data.clip_start, scene.camera.data.clip_end = .10, 450
    lights, cast = [], {}
    prefix = args.shore or ('years' if args.years else 'tower' if args.tower else 't')
    for tick in args.ticks:
        rows = [list(map(float, line.split())) for line in export(tick).splitlines()]
        # Сравнение поз разных ревизий с одной и той же камеры C++.
        key = f'{prefix}{args.plan}-{args.beat}-{tick}.lens'
        if args.save_lens:
            (folder / key).write_text(' '.join(map(str, rows[0])), encoding='ascii')
        if args.match_lens:
            rows[0] = list(map(float, (args.match_lens / key).read_text(encoding='ascii').split()))
        x, y, z, u, v, w, fov, cut = rows[0]
        scene.camera.data.lens = 18/math.tan(math.radians(fov*.5))
        scene.camera.location = point((x, y, z))
        scene.camera.rotation_euler = (point((u, v, w))-scene.camera.location).to_track_quat('-Z', 'Y').to_euler()
        for item, row in zip(props, rows[1:1+count], strict=True):
            item.hide_render = not row[6]
            if row[6]:
                item.matrix_world = transform(row) @ Matrix.Diagonal([*row[7:10], 1.])
        if not lights:
            lights = [op('Practical', bpy.data.lights.new('Lamp', 'POINT')) for _ in rows[3+count:]]
        for lamp, values in zip(lights, rows[3+count:], strict=True):
            lamp.location = point(values[:3])
            lamp.data.energy, lamp.data.color, lamp.data.shadow_soft_size = values[6]/9., values[3:6], .07
        for name, actor in zip(('hero', 'utug'), rows[1+count:3+count], strict=True):
            pose = folder / (name+'.bin')
            if name not in cast:
                source = Source(args.utug, name) if name == 'utug' else Source(args.data, 'hero')
                studio.actor(source, pose, name)
                cast[name] = [scene.objects[name+'_'+layer] for layer in LAYERS[:-1]]
            else:
                with pose.open('rb') as src:
                    if src.read(4) != b'WALK':
                        raise ValueError('Expected WALK')
                    for obj in cast[name]:
                        mesh = obj.data
                        values = np.fromfile(src, '<f4', len(mesh.vertices)*6).reshape(-1, 6)
                        mesh.vertices.foreach_set('co', (values[:, :3]*AXIS*.01).ravel())
                        mesh.normals_split_custom_set_from_vertices(values[:, 3:]*AXIS)
                        mesh.update()
            for item in cast[name]:
                item.matrix_world = transform(actor+[0., 0.])
        scene.render.filepath = str((folder/f'{prefix}{args.plan}-{tick}.jpg').resolve())
        bpy.ops.render.render(write_still=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ('data', 'utug', 'out'):
        parser.add_argument(key, type=Path)
    parser.add_argument('--exporter', type=Path, help='Бинарный файл WaveExport из контрольной ревизии')
    lens = parser.add_mutually_exclusive_group()
    lens.add_argument('--save-lens', action='store_true', help='Записать параметры камеры для повторного рендера')
    lens.add_argument('--match-lens', type=Path, help='Каталог scene с параметрами контрольной камеры')
    parser.add_argument('--samples', type=int, default=5)
    parser.add_argument('--width', type=int, default=672)
    parser.add_argument('--plan', type=int, default=7, choices=range(4, 11))
    parser.add_argument('--shore', choices=('shore', 'quiet', 'echo'), help='Берег, исход 6, со знаком или без')
    parser.add_argument('--years', action='store_true', help='После моста, исход 7')
    parser.add_argument('--tower', action='store_true')
    parser.add_argument('--beat', type=int, default=1, choices=(0, 1))
    parser.add_argument('ticks', nargs='+', type=int, help='1/120 s')
    main(parser.parse_args())
