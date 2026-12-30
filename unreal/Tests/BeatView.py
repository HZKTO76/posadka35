"""Scene 18, Blender Cycles with the P35H pair, handset and Torp 3 meshes.
Run from unreal/ with ../tools/unreal on PYTHONPATH after the C++ export.
python3 -B Tests/BeatView.py DATA UTUGDATA BAKED/3 phone.p35 POSES Beat.jpg
"""
import argparse
import csv
import json
from math import radians
from pathlib import Path
import sys

import bpy
import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
from DuoPoseView import Source, studio
from RoofSlideView import Reader, laminate, op, point, setup


def render(args):
    scene = setup(args.samples, 1)
    scene.render.image_settings.file_format = 'JPEG'
    scene.render.image_settings.quality = 93
    scene.render.threads = args.threads
    scene.render.resolution_x, scene.render.resolution_y = 1148, 480
    scene.render.resolution_percentage = args.percent
    scene.camera.data.clip_start = .01
    scene.camera.data.sensor_fit = 'HORIZONTAL'
    scene.cycles.max_bounces = 5
    scene.cycles.sample_clamp_indirect = 4.
    scene.world.color = (.018, .033, .061)
    # Night review lighting in lieu of the running game world. No changes to
    # the car, poses, phone or materials apart from the existing glass preview.
    for obj in tuple(scene.objects):
        if obj.type == 'LIGHT':
            bpy.data.objects.remove(obj, do_unlink=True)
    for pos, aim, watts, diameter, tint in (
            ((31., 15., 110.), (-21., 35., 105.), 1.72, .29, (.67, .78, 1.)),
            ((28., -28., 109.), (-21., -35., 107.), 1.21, .31, (1., .64, .36)),
            ((22., -9., 116.), (-27., 29., 111.), 1.42, .22, (1., .69, .51)),
            ((-57., 120., 128.), (-27., 33., 108.), 24., .37, (.31, .62, 1.)),
            ((2., 123., 115.), (-21., 35., 108.), 33., .66, (.39, .72, 1.)),
            ((-27., -128., 128.), (-20., -34., 107.), 48., .76, (1., .56, .31)),
            ((-243., 45., 149.), (-30., 0., 108.), 99., .65, (.55, .76, 1.))):
        source = bpy.data.lights.new('Spill', 'AREA')
        source.energy, source.size, source.color = watts, diameter, tint
        studio.aim(op('Spill', source), point(pos), point(aim))

    car = args.car.resolve()
    info = json.loads((car/'lineup.json').read_bytes())
    if info['source'] != 3 or info['variant'] != 3 or len(info['hubs']) != 4:
        raise ValueError('Expected a VAZ-2114 from Coachwork.cpp')
    reader = Reader(args.data)
    for i in range(15):
        reader.place(str(car/f'torp_{i}'), (0., 0., 0.))
    for tag, hub in zip(('fl', 'fr', 'rl', 'rr'), info['hubs']):
        reader.place('torp_wheel_'+tag, point(hub))
    reader.place('saray_steering', point(info['steeringOffset']))
    laminate(reader.materials[2], reader.rows[2]['opacity'])

    for who, data in [('utug', args.utug), ('hero', args.data)]:
        file = args.poses/(who+'.bin')
        # The C++ exporter has already applied the 2114 seat transforms.
        # Refuse accidentally swapped streams or actors at the origin.
        vertices = np.fromfile(file, dtype='<f4', offset=4).reshape((-1, 6))
        side = -1. if who == 'utug' else 1.
        if not np.isfinite(vertices).all() or side*vertices[:, 1].mean() < 15.:
            raise ValueError('Unexpected seat or invalid coordinates for '+who)
        studio.actor(Source(data, who), file, who)
    with (args.poses/'phone.csv').open(encoding='utf8', newline='') as stream:
        pose, = csv.DictReader(stream)
    center = tuple(float(pose[axis]) for axis in 'xyz')
    if not np.isfinite(center).all() or center[1] <= 0.:
        raise ValueError('Expected the phone in the passenger’s hands')
    phone = reader.place(str(args.phone.resolve().with_suffix('')), point(center))
    pitch, yaw, roll = (radians(float(pose[a])) for a in ('pitch', 'yaw', 'roll'))
    phone.rotation_euler = (roll, -pitch, -yaw)
    studio.aim(scene.camera, point(args.eye), point(args.focus))
    lens = scene.camera.data
    lens.lens = args.lens
    lens.dof.use_dof = True
    lens.dof.focus_distance = (point(args.eye)-point(args.focus)).length
    lens.dof.aperture_fstop = 7.1
    scene.render.filepath = str(args.out.resolve())
    bpy.ops.render.render(write_still=True)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for name in ('data', 'utug', 'car', 'phone', 'poses', 'out'):
        cli.add_argument(name, type=Path)
    cli.add_argument('--eye', type=float, nargs=3, default=(163., 4., 117.))
    cli.add_argument('--focus', type=float, nargs=3, default=(-13., 2., 108.))
    cli.add_argument('--lens', type=float, default=44.)
    cli.add_argument('--percent', type=int, default=100)
    cli.add_argument('--samples', type=int, default=18)
    cli.add_argument('--threads', type=int, default=4)
    render(cli.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else sys.argv[1:]))
