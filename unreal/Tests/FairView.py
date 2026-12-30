"""№31. Ракурсы ярмарки вне UE. Положения см. в экспорте Tests/FairStall.cpp.
После восстановления данных, с bpy 4.3 и ../tools/unreal в PYTHONPATH из unreal/:
  python -B Tests/FairView.py Content/PosadkaData Saved/Fair
Используются настоящие тайлы P35M и © участники OpenStreetMap, ODbL 1.0.
Тональная кривая, свет неба и перевод лм в Вт Cycles приближённые.
Без транспорта, актёров, интерфейса и эффекта смены камеры.
"""
import argparse
import csv
import json
from math import radians
from pathlib import Path
import sys

import bpy
from mathutils import Matrix
from preview import Reader, point, op


def load_tiles(reader, root, origin):
    world = json.loads((root/'runtime/world.json').read_bytes())
    for tile in world['tiles']:
        center = point(tile['center'])
        if max(abs(center[i]-origin[i]) for i in (0, 1)) > 180.:
            continue
        reader.place(tile['mesh'], center)
        reader.place(tile['deco'], center)
        for group in tile['foliage']:
            for x, y, z, angle, scale in group['instances']:
                where = point((x, y, z))
                if (origin-where).length < 64.:
                    reader.place(group['mesh'], where, -radians(angle), scale)


def render(args):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    reader = Reader(args.data)
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.render.threads_mode, scene.render.threads = 'FIXED', args.threads
    scene.render.resolution_x, scene.render.resolution_y = 1024, 428
    scene.render.resolution_percentage = args.percent
    scene.render.image_settings.file_format = 'JPEG'
    scene.render.image_settings.color_mode = 'RGB'
    scene.render.image_settings.quality = 89
    scene.cycles.seed = 35
    scene.cycles.samples, scene.cycles.max_bounces = args.samples, 4
    scene.cycles.use_denoising = True
    scene.cycles.sample_clamp_indirect = 4.
    scene.view_settings.view_transform = 'AgX'
    scene.view_settings.look = 'AgX - Medium High Contrast'
    scene.world = bpy.data.worlds.new('Evening')
    scene.world.color = (.141, .203, .286)
    with (args.out/'fair-lens.csv').open(encoding='utf8', newline='') as stream:
        rows = {r['id']: r for r in csv.DictReader(stream)}
    spots = {k: point([100.*float(row[c+'_m']) for c in 'xyz']) for k, row in rows.items()}
    yaw = -radians(float(rows['stall']['yaw_deg']))
    origin = spots['stall']
    load_tiles(reader, args.data, origin)
    for name in ('stall', 'cash'):
        reader.place(str((args.out/name).resolve()), spots[name], yaw)

    # Параметры локальной лампы, шторок и оптики из PosadkaFairWorld.cpp.
    lamp = bpy.data.lights.new('Canopy', 'POINT')
    lamp.energy, lamp.shadow_soft_size = 970.*.049, .12
    lamp.color = (1., .61, .28)
    lamp.use_custom_distance, lamp.cutoff_distance = True, 4.30
    lamp.use_shadow = True
    basis = Matrix.Rotation(yaw, 3, 'Z')
    op('Canopy', lamp).location = origin + basis @ point((-151., 0., 309.))
    warm = bpy.data.lights.new('Chain', 'POINT')
    warm.energy, warm.shadow_soft_size = 560.*.049, .18
    warm.color = (1., .73, .37)
    warm.use_custom_distance, warm.cutoff_distance = True, 2.75
    warm.use_shadow = False
    op('Chain', warm).location = origin + basis @ point((-63., 0., 211.))
    scene.view_settings.exposure = 1.5
    scene.camera = op('Camera', bpy.data.cameras.new('Fair'))
    lens = scene.camera.data
    lens.clip_start, lens.clip_end = .02, 500.
    lens.sensor_fit = 'HORIZONTAL'
    for eye, target, angle in (('wide', 'aim', args.wide), ('close', 'grip', args.close)):
        scene.camera.location = spots[eye]
        scene.camera.rotation_euler = (spots[target]-spots[eye]).to_track_quat('-Z', 'Y').to_euler()
        lens.angle = radians(angle)
        scene.render.filepath = str((args.out/('Fair-'+eye+'.jpg')).resolve())
        bpy.ops.render.render(write_still=True)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('data', type=Path)
    cli.add_argument('out', type=Path)
    cli.add_argument('--samples', type=int, default=16)
    cli.add_argument('--percent', type=int, default=100)
    cli.add_argument('--threads', type=int, default=4)
    cli.add_argument('--wide', type=float, default=96.)
    cli.add_argument('--close', type=float, default=38.)
    render(cli.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else sys.argv[1:]))
