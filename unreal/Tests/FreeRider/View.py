"""Review the paired ride with P35H, P35M and the game phone mesh. Blender 4.3."""
import argparse
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import bpy
import numpy as np
from mathutils import Matrix
from DoorMotionView import vehicle
from FaceStage.ReleaseView import Source, aim, apply, meshes, studio
from SillWheel import wheel_transform
from preview import AXIS, VERTEX, Reader, point


def render(args):
    scene = studio(args.samples, False)
    scene.render.resolution_x, scene.render.resolution_y = (512, 288) if args.clip else (768, 432)
    scene.render.image_settings.file_format = 'JPEG'
    scene.render.image_settings.quality = 93
    scene.view_settings.exposure = .42
    _, center = vehicle(args.data, args.panels)
    rotation, shift = wheel_transform(args.sill, args.steer)
    wheel = Reader(args.data).place("saray_steering", center + point(shift))
    axes = Matrix.Diagonal((1., -1., 1.))
    wheel.rotation_mode = 'QUATERNION'
    wheel.rotation_quaternion = (axes @ Matrix(rotation.tolist()) @ axes).to_quaternion()
    scene.camera.data.lens = args.lens
    target = center + point((-26., 0., 100.))
    aim(scene.camera, center + point((args.x, 0., args.z)), target)
    for lamp in scene.objects:
        if lamp.type == 'LIGHT':
            aim(lamp, lamp.location, target)
    light = bpy.data.lights.new('Windshield', type='AREA')
    light.energy, light.size = 4., .78
    fill = bpy.data.objects.new('Windshield', light)
    scene.collection.objects.link(fill)
    fill.location = center + point((37., 1., 124.))
    aim(fill, fill.location, target)
    cast = []
    for rider in (False, True):
        objects = set(scene.objects)
        utug = (args.actor == 'utug') != rider
        parts = meshes(Source(args.utug, 'utug') if utug else args.data,
                       glasses=args.glasses and not rider and not utug)
        cast.append((parts, 4 + 24*sum(count for _, count in parts)))
        for obj in set(scene.objects) - objects:
            obj.location = center + point((-30., 36. if rider else -36., 24.5))
            obj.hide_render = args.before and rider
    args.out.parent.mkdir(exist_ok=True, parents=True)
    with TemporaryDirectory() as folder:
        phone = None

        def draw(time, target_file):
            nonlocal phone
            frame = subprocess.check_output([args.exe.resolve(), args.data, args.utug, args.actor,
                                             str(time), str(args.steer)])
            for parts, size in cast:
                apply(parts, frame[:size])
                frame = frame[size:]
            if frame[:4] != b'P35M':
                raise ValueError('missing passenger phone')
            if not args.before:
                if phone is None:
                    path = Path(folder)/'device.p35'
                    path.write_bytes(frame)
                    phone = Reader(args.data).place(str(path.with_suffix('')), center).data
                else:
                    # P35M topology and finish stay fixed. Use the new Mount from C++.
                    v = np.frombuffer(frame, VERTEX, count=len(phone.vertices), offset=24)
                    phone.vertices.foreach_set("co", (v["p"]*AXIS*.01).ravel())
                    phone.update()
                    phone.normals_split_custom_set_from_vertices(v["n"]*AXIS)
            scene.render.filepath = str(target_file.resolve())
            bpy.ops.render.render(write_still=True)

        if not args.clip:
            draw(args.seconds, args.out)
            return
        if args.before or args.steer:
            raise ValueError('the glance clip uses both actors and neutral steering')
        path = Path(folder)/'pair.jpg'
        label = 'Царёв за рулём' if args.actor == 'tsarev' else 'Утюг за рулём'
        tags = ("pad=512:352:0:35:color=0x121a24,"
                "drawtext=font='DejaVu Sans':text='" + label + "':fontsize=16:fontcolor=white:x=12:y=8,"
                "drawtext=font='DejaVu Sans':text='ВАЗ-2114':fontsize=14:fontcolor=0x69E1BD:x=w-tw-12:y=10,"
                "drawtext=font='DejaVu Sans':text='Позы из C++    /    Blender 4.3 Cycles    /    Вне UE':"
                "fontsize=13:fontcolor=0xbfcdda:x=12:y=331")
        cmd = ['ffmpeg', '-v', 'error', '-y', '-f', 'image2pipe', '-framerate', '24', '-vcodec',
               'mjpeg', '-i', 'pipe:0', '-vf', tags, '-an', '-pix_fmt', 'yuv420p', '-c:v', 'libx264',
               '-crf', '23', '-movflags', '+faststart', args.out]
        with subprocess.Popen(cmd, stdin=subprocess.PIPE) as proc:
            for i in range(96):
                draw((64+i)/24., path)
                proc.stdin.write(path.read_bytes())
            proc.stdin.close()
            if proc.wait():
                raise RuntimeError('FFmpeg failed')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ('exe', 'sill', 'data', 'utug', 'out'):
        parser.add_argument(key, type=Path)
    parser.add_argument('--panels', type=Path, required=True)
    parser.add_argument('--actor', choices=('utug', 'tsarev'), required=True)
    parser.add_argument('--clip', action='store_true', help='four seconds at 24 Hz to MP4 via FFmpeg')
    parser.add_argument('--before', action='store_true', help='former empty seat, use straight steering')
    parser.add_argument('--steer', type=float, default=0.)
    parser.add_argument('--seconds', type=float, default=5.)
    parser.add_argument('--x', type=float, default=133.)
    parser.add_argument('--z', type=float, default=127.)
    parser.add_argument('--lens', type=float, default=35.)
    parser.add_argument('--samples', type=int, default=8)
    parser.add_argument('--glasses', action='store_true', help='include Tsarev driving glasses when he drives')
    render(parser.parse_args())
