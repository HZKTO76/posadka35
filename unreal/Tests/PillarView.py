"""Static Niva 21214. Blender 4.3 Cycles, project P35M geometry outside UE.
Run from unreal/ under bpy. The same lens, lights, materials, ride and seed
are used for the entire series. Inputs in UE centimetres, left mirror exported in its deformed pose.
"""
import argparse
import json
from pathlib import Path
import sys

import bpy
from mathutils import Quaternion, Vector

sys.path.insert(0, str(Path('Tests').resolve()))
import RoofSlideView as studio


class Panels:
    def __init__(self, args):
        self.args = args

    def __truediv__(self, name):
        if self.args.impact and name in ('klassik_0', 'klassik_10', 'klassik_12'):
            return self.args.impact/name
        if name in ('klassik_10', 'klassik_11'):
            return self.args.split/name
        return self.args.stock/name


def stage(samples, width):
    scene = studio.setup(samples, 1)
    eye = scene.camera
    eye.data.lens = 55.
    eye.location = (-2.05, 3.55, 1.90)
    focus = Vector((-.27, .68, 1.01))
    eye.rotation_euler = (focus-eye.location).to_track_quat('-Z', 'Y').to_euler()
    scene.render.resolution_x = width
    scene.render.resolution_y = width*3//4
    scene.render.threads = 2
    bpy.data.objects['Plane'].data.transform(studio.Matrix.Diagonal((20., 20., 1., 1.)))
    scene.world.color = (.054, .065, .083)
    scene.view_settings.exposure = -.35
    for lamp, (pos, power, w, h, tone) in zip(
            (o for o in scene.objects if o.type == 'LIGHT'), (
                ((.30, 3.2, 4.15), 220., 3.9, .20, (.74, .88, 1.)),
                ((1.08, 3.08, 1.25), 21., 2.3, .086, (1., .84, .61)),
                ((.40, -2.4, 2.68), 115., 3.55, .42, (.67, .78, 1.)),
                ((-1.95, 1.80, .51), 32., 1.8, .18, (.92, .96, 1.)))):
        lamp.location = pos
        lamp.rotation_euler = (focus-lamp.location).to_track_quat('-Z', 'Y').to_euler()
        light = lamp.data
        light.energy, light.size, light.size_y, light.color = power, w, h, tone
    for position, target, width, height, power in (
            ((.92, 2.8, 2.88), (-.33, .7, 1.44), 2.65, .045, 3.5),
            ((-.35, 2.8, .22), (-.25, .7, .34), 1.9, .20, 8.)):
        data = bpy.data.lights.new('Strip', 'AREA')
        data.shape = 'RECTANGLE'
        data.size, data.size_y, data.energy = width, height, power
        data.color = (.73, .85, 1.)
        lamp = studio.op('Strip', data)
        lamp.location = position
        lamp.rotation_euler = (Vector(target)-lamp.location).to_track_quat('-Z', 'Y').to_euler()
    return scene


def run(args):
    info = json.loads((args.stock/'lineup.json').read_text())
    body = dict(body_x=0, body_y=0, body_z=0, qx=0, qy=0, qz=0, qw=1)
    hubs = [dict(body, wheel=i, bare=0, x=x*.01, y=y*.01, z=z*.01)
            for i, (x, y, z) in enumerate(info['hubs'])]
    yaw, origin = Quaternion(), Vector((0., 0., 0.))
    scene = stage(args.samples, args.width)
    studio.vehicle(args, Panels(args), body, hubs, yaw, origin)
    reader = studio.Reader(Path('Content/PosadkaData').resolve())
    for side in 'lr':
        source = args.impact if side == 'l' and args.impact else args.split
        reader.place(str((source/f'niva_mirror_{side}').resolve()), origin)
    print('Blender', bpy.app.version_string, 'Cycles, P35M outside UE', flush=True)
    print('Camera', tuple(scene.camera.location), scene.camera.data.lens, 'mm, samples', args.samples)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    scene.render.filepath = str(args.output.resolve())
    bpy.ops.render.render(write_still=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ('stock', 'split', 'output'):
        parser.add_argument(key, type=Path)
    parser.add_argument('--impact', type=Path, help='Replace K0, K10, K12 and posed left mirror together')
    parser.add_argument('--wheels', type=Path, default=Path('Saved/Fair/wheels'))
    parser.add_argument('--brakes', type=Path, default=Path('Saved/Fair/brakes'))
    parser.add_argument('--samples', type=int, default=12)
    parser.add_argument('--width', type=int, default=864)
    run(parser.parse_args())
