"""Fixed camera for the Utug WALK export in Blender 4.3 Cycles.

Run from unreal/ with PYTHONPATH=../tools/unreal:Content/Python:Tests.
The 2114 uses the 15 intact baked stock body panels and the wheels from PosadkaData.
"""
import argparse
import json
from pathlib import Path
import subprocess

import bpy
from FaceStage.ReleaseView import Source, aim, apply, meshes, studio
from preview import Reader, point


def vehicle(data, panels):
    # The same P35M reader, units, Y reflection and PBR maps as garage_review.
    # Layout(3) preserves Cabin(3).Driver.X = 20 - 50 cm. Position the car
    # relative to the standing actor; no panel or hand positions are animated here.
    car = json.loads((data/'runtime/world.json').read_text(encoding='utf-8'))['vehicles'][3]
    if car['body'] != 'torp' or len(car['wheels']) != 4:
        raise ValueError('Expected the 2114 (torp) in vehicles[3]')
    driver_x = -30.
    center = point((-(driver_x+38.), 148.5, 0.))
    reader = Reader(data)
    for i in range(15):
        reader.place(str(panels.resolve()/f'torp_{i}'), center)
    for wheel in car['wheels']:
        reader.place(wheel['model'], center+point(wheel['position']))


def render(args):
    scene = studio(args.samples, False)
    parts = meshes(Source(args.utug, 'utug'))
    size = 4+24*sum(count for _, count in parts)
    scene.render.resolution_x, scene.render.resolution_y = 576, 480
    scene.render.image_settings.file_format = 'JPEG'
    scene.render.image_settings.quality = 95
    scene.view_settings.exposure = .34
    scene.camera.data.lens = 55
    aim(scene.camera, (2.51, .62, 1.55), (.03, -.278, 1.156))
    for ob in scene.objects:
        if ob.type == 'LIGHT':
            aim(ob, ob.location, (.07, -.14, 1.23))
    vehicle(args.data, args.panels)
    args.out.mkdir(exist_ok=True, parents=True)
    cmd = [args.exe.resolve(), args.data, args.utug]
    names = ('idle', 'reach', 'door')
    if args.clip:
        cmd.append('--clip')
        names = [f'{i:02d}' for i in range(24)]
    with subprocess.Popen(cmd, stdout=subprocess.PIPE) as proc:
        for name in names:
            frame = proc.stdout.read(size)
            if len(frame) != size:
                raise ValueError(f'Short WALK pose: {name}')
            apply(parts, frame)
            scene.render.filepath = str(args.out.resolve()/f'{name}.jpg')
            bpy.ops.render.render(write_still=True)
        if proc.stdout.read(1) or proc.wait():
            raise RuntimeError('Invalid WALK stream')


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('exe', 'data', 'utug', 'out'):
        cli.add_argument(key, type=Path)
    cli.add_argument('--panels', type=Path, required=True)
    cli.add_argument('--clip', action='store_true')
    cli.add_argument('--samples', type=int, default=12)
    render(cli.parse_args())
