"""Full-height check of the 2114 driver's sill, Blender 4.3 Cycles.

From unreal/ with PYTHONPATH=../tools/unreal:Content/Python:Tests:
python -B Tests/SillView.py EXE DATA UTUG OUT --panels PATH --actor tsarev --frames 0,1,2
Use --view high for a second look down between the door and the sill.
Use --insert for the cut at 2.5 seconds and --lock for a fixed cabin lens.
Each actor uses his own P35H geometry, UVs and textures. No pose is interpolated.
"""
import argparse
import math
from pathlib import Path
import subprocess

import bpy
from mathutils import Matrix
from SillWheel import wheel_transform
from DoorMotionView import PANEL, vehicle
from FaceStage.ReleaseView import Source, aim, apply, meshes, studio
from preview import point, Reader


# Blender metres relative to the standing actor. Look from behind the moving
# edge of the door so that the open leaf does not hide the feet on approach.
VIEWS = {
    'knee': ((-.55, 1.53, .76), (.08, -.53, .70), 53.),
    'side': ((-1.58, 2.38, 1.22), (-.04, -.42, .87), 44.),
    'high': ((-.98, 1.77, 3.12), (0., -.46, .65), 42.),
}


def render(args):
    scene = studio(args.samples, False)
    parts = meshes(Source(args.utug, 'utug') if args.actor == 'utug' else args.data, glasses=args.glasses)
    size = 4 + 24*sum(count for _, count in parts)
    if args.insert:
        scene.render.resolution_x, scene.render.resolution_y = args.width, 9*args.width//16
    else:
        scene.render.resolution_x = scene.render.resolution_y = 576
    scene.render.image_settings.file_format = 'JPEG'
    scene.render.image_settings.quality = 94
    scene.view_settings.exposure = .34
    eye, focus, scene.camera.data.lens = VIEWS[args.view]
    inside, _ = map(float, subprocess.check_output([args.exe.resolve(), '--clock']).split())
    aim(scene.camera, eye, focus)
    for light in scene.objects:
        if light.type == 'LIGHT':
            aim(light, light.location, (.02, -.42, .78))

    door, center = vehicle(args.data, args.panels)
    if args.insert:
        # Soft studio bounce at the windshield, shared by comparison shots.
        lamp = bpy.data.lights.new("Windshield", type="AREA")
        lamp.energy, lamp.size = 2.3, .52
        fill = bpy.data.objects.new("Windshield", lamp)
        scene.collection.objects.link(fill)
        fill.location = center + point((18., 1., 124.))
        aim(fill, fill.location, center + point((-36., -36., 108.)))
    rotation, shift = wheel_transform(args.exe, args.steer)
    wheel = Reader(args.data).place("saray_steering",center+point(shift))
    # The P35M importer flips UE Y. Reflect both sides of the rotation.
    axes = Matrix.Diagonal((1.,-1.,1.))
    wheel.rotation_mode = 'QUATERNION'
    wheel.rotation_quaternion = (axes @ Matrix(rotation.tolist()) @ axes).to_quaternion()
    args.out.mkdir(exist_ok=True, parents=True)
    cmd = [args.exe.resolve(), args.data, args.utug, args.actor, args.frames]
    if args.before:
        cmd.extend([str(args.hz), 'before'])
    else:
        cmd.extend([str(args.hz), 'left', '0' if args.old_grip else str(args.steer)])
    with subprocess.Popen(cmd, stdout=subprocess.PIPE) as proc:
        for key in args.frames.split(','):
            transform = proc.stdout.read(PANEL.size)
            frame = proc.stdout.read(size)
            if len(transform) != PANEL.size or len(frame) != size:
                raise ValueError(f'Incomplete panel or WALK pose for {args.actor} at {key}')
            x, y, yaw = PANEL.unpack(transform)
            if not all(map(math.isfinite, (x, y, yaw))):
                raise ValueError(f'Invalid door transform at {key}')
            door.location = center + point((x, y, 0.))
            door.rotation_euler.z = -math.radians(yaw)
            if args.insert:
                t = int(key)/args.hz - inside
                if args.glasses:
                    bpy.data.objects['Glasses'].hide_render = t < 0
                if t >= 0:
                    lens = subprocess.check_output([args.exe.resolve(), '--lens', str(0 if args.lock else t), str(args.steer)])
                    values = list(map(float, lens.split()))
                    scene.camera.data.lens = scene.camera.data.sensor_width / (2*math.tan(math.radians(values[6])/2))
                    aim(scene.camera, center + point(values[:3]), center + point(values[3:6]))
                else:
                    scene.camera.data.lens = VIEWS[args.view][2]
                    aim(scene.camera, eye, focus)
            apply(parts, frame)
            name = f'{args.actor}_{args.view}_{int(key):02d}.jpg'
            scene.render.filepath = str(args.out.resolve()/name)
            bpy.ops.render.render(write_still=True)
        if proc.stdout.read(1) or proc.wait():
            raise RuntimeError('Invalid panel/WALK stream')


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('exe', 'data', 'utug', 'out'):
        cli.add_argument(key, type=Path)
    cli.add_argument('--panels', type=Path, required=True)
    cli.add_argument('--actor', choices=('utug', 'tsarev'), required=True)
    cli.add_argument('--width', type=int, choices=(512, 640, 768, 960), default=768)
    cli.add_argument('--lock', action='store_true', help='lock the opening camera inside for comparison')
    cli.add_argument('--steer', type=float, default=0., help='front wheel angle in radians')
    cli.add_argument('--old-grip', action='store_true', help='compare the former centred hands at the same rim angle')
    cli.add_argument('--insert', action='store_true', help='use the game camera for the seated shot')
    cli.add_argument('--before', action='store_true', help='short 15-degree pull, frames 0..8')
    cli.add_argument('--frames', required=True, help='comma-separated frame indices')
    cli.add_argument('--view', choices=VIEWS, default='side')
    cli.add_argument('--hz', type=int, choices=(20, 30, 60, 120), default=20)
    cli.add_argument('--samples', type=int, default=5)
    cli.add_argument('--glasses', action='store_true', help='show driving glasses from the cabin cut')
    options = cli.parse_args()
    indices = options.frames.split(',')
    if not all(i.isascii() and i.isdecimal() for i in indices) or len(set(map(int, indices))) != len(indices):
        cli.error('--frames requires distinct nonnegative integers, e.g. 0,1,2')
    if options.glasses and (not options.insert or options.actor != 'tsarev' or options.before):
        cli.error('--glasses requires the Tsarev driver shot with --insert')
    render(options)
