"""Хват водителя через лобовое стекло ВАЗ-2114. Blender 4.3 вне UE.
python Tests/GripReview.py EXE DATA UTUG phone.p35 OUT --panels BAKED/3 --actor hero --samples 2
"""
import argparse
from pathlib import Path
import subprocess
from math import cos, pi, radians, sin
from tempfile import TemporaryDirectory

import bpy
import numpy as np
from mathutils import Matrix, Vector
from StationExchange import stage, person, aim, point, NAMES, Source, hero_preview, obj

EYE, TARGET, LENS = (132., -12., 162.), (10., -36., 87.5), 89.
WIDTH, HEIGHT = 720, 552


def review(args, folder):
    scene, phone = stage(args)
    scene.render.resolution_x, scene.render.resolution_y = WIDTH, HEIGHT
    scene.camera.data.lens = LENS
    aim(scene.camera, point(EYE), point(TARGET))
    bpy.context.view_layer.update()
    wheel = scene.objects['saray_steering']
    projection = scene.camera.calc_matrix_camera(bpy.context.evaluated_depsgraph_get(), x=WIDTH, y=HEIGHT)
    view = np.asarray(projection @ scene.camera.matrix_world.inverted() @ wheel.matrix_world)
    xyz = np.empty((len(wheel.data.vertices), 3), np.float32)
    wheel.data.vertices.foreach_get('co', xyz.ravel())
    clip = xyz @ view[:, :3].T + view[:, 3]
    if (clip[:, 3] <= 0).any() or (np.abs(clip[:, :2]) >= clip[:, 3:]).any():
        raise ValueError('Steering wheel is outside the frame')

    # В обеих версиях один спуск, такт, пассажир, телефон и реплика водителя.
    # В EXE имя всегда указывает на пассажира, а в CLI обзора — на водителя.
    pose = folder/'pose.bin'
    x, y, z, pitch, yaw, roll = person(args, pose, 'after', args.tick, 'seat', args.actor)
    phone.location = point((x, y, z))
    phone.rotation_euler = (radians(roll), -radians(pitch), -radians(yaw))
    source = Source(args.data if args.driver == 'hero' else args.utug, args.driver)
    if args.video:
        scene.render.resolution_x, scene.render.resolution_y = 396, 304
        scene.render.use_persistent_data = True
        movie(args, folder, scene, wheel, source, pose)
        return
    for role in ('drive', 'grip'):
        subprocess.check_output([args.exe.resolve(), args.data, args.utug, pose, args.actor,
                                 args.result, 'after', str(args.tick), role])
        raw = pose.read_bytes()
        glasses = args.driver == 'hero'
        if raw[:4] != (b'CAR1' if glasses else b'WALK'):
            raise ValueError(f'Unexpected {role} stream')
        if role == 'drive':
            shift = Vector((.24, -.36, -.245)) if glasses else Vector()
            hero_preview.place(source, pose, shift, Matrix.Identity(3), (0., 0., 0., 0.),
                               lambda layer, mesh: obj(args.driver+'_'+layer, mesh))
            body = scene.objects[args.driver+'_Body'].data
            count = len(body.vertices)
            first = raw
        else:
            # Не меняем объекты, UV, материалы или случайную выборку Cycles.
            # Обновляем ровно тот же Body координатами и нормалями от EXE.
            if raw[4+count*24:] != first[4+count*24:]:
                raise ValueError('Non-body layers changed between drive and grip')
            if raw == first:
                raise ValueError('No grip change in the exported pose')
            values = np.frombuffer(raw, '<f4', count*6, offset=4).reshape(count, 6)
            body.vertices.foreach_set('co', (values[:, :3]*hero_preview.AXIS*.01).ravel())
            body.update()
            body.normals_split_custom_set_from_vertices(values[:, 3:]*hero_preview.AXIS)
            body.update()
        scene.render.filepath = str(folder/(role+'.png'))
        bpy.ops.render.render(write_still=True)


def movie(args, folder, scene, wheel, source, pose):
    # Проверочный поворот при фиксированной фазе диалога. Ось UE
    # отражена по Y в preview.point, поэтому знак вращения меняется.
    pivot = point((10., -36., 87.5))
    axis = Vector((cos(.42), 0., sin(.42)))
    initial = wheel.matrix_world.copy()
    labels = ("tile=2x1,pad=iw:ih+34:0:34:0x101c28,"
              "drawtext=font='DejaVu Sans':fontsize=17:fontcolor=white:x=14:y=7:text='До',"
              "drawtext=font='DejaVu Sans':fontsize=17:fontcolor=white:x=w/2+14:y=7:text='После',"
              "drawtext=font='DejaVu Sans':fontsize=15:fontcolor=0xffcf95:x=w-tw-14:y=8:"
              "text='Blender 4.3 Cycles вне UE'")
    dest = folder/'turn.mp4'
    cmd = ['ffmpeg', '-loglevel', 'error', '-f', 'image2pipe', '-framerate', '40',
           '-vcodec', 'png', '-i', 'pipe:0', '-vf', labels, '-an', '-r', '20',
           '-c:v', 'libx264', '-pix_fmt', 'yuv420p', '-threads', '2', '-crf', '23',
           '-movflags', '+faststart', dest]
    frame = folder/'turn.png'
    scene.render.filepath = str(frame)
    with subprocess.Popen(cmd, stdin=subprocess.PIPE) as proc:
        for tick in range(31):
            steer = .28*(1.-cos(2*pi*tick/30))
            rotation = Matrix.Rotation(3.2*steer, 4, axis)
            wheel.matrix_world = Matrix.Translation(pivot) @ rotation @ Matrix.Translation(-pivot) @ initial
            for role in ('drive', 'grip'):
                subprocess.check_output([args.exe.resolve(), args.data, args.utug, pose,
                                         args.actor, args.result, 'after', str(args.tick), role, str(steer)])
                if not tick and role == 'drive':
                    shift = Vector((.24, -.36, -.245)) if args.driver == 'hero' else Vector()
                    hero_preview.place(source, pose, shift, Matrix.Identity(3), (0., 0., 0., 0.),
                                       lambda layer, mesh: obj(args.driver+'_'+layer, mesh))
                    body = scene.objects[args.driver+'_Body'].data
                values = np.frombuffer(pose.read_bytes(), '<f4', len(body.vertices)*6, offset=4).reshape(-1, 6)
                body.vertices.foreach_set('co', (values[:, :3]*hero_preview.AXIS*.01).ravel())
                body.update()
                body.normals_split_custom_set_from_vertices(values[:, 3:]*hero_preview.AXIS)
                body.update()
                bpy.ops.render.render(write_still=True)
                proc.stdin.write(frame.read_bytes())
    if proc.returncode:
        raise subprocess.CalledProcessError(proc.returncode, cmd)
    dest.replace(args.out/f'GripReview-{args.driver}.mp4')


def board(args, folder):
    title = f'{NAMES[args.driver]} за рулём   /   ВАЗ-2114'
    cmd = ['convert', '-background', '#101c28', '-pointsize', '22']
    for file, label, description in (('drive.png', 'До', title),
                                     ('grip.png', 'После', 'Blender 4.3 Cycles вне UE')):
        cmd.extend(['(', file, '+repage', '-gravity', 'north', '-splice', '0x50',
                    '-gravity', 'northwest', '-font', 'DejaVu-Sans-Bold', '-fill', '#ffcf95',
                    '-annotate', '+20+11', label, '-gravity', 'northeast',
                    '-font', 'DejaVu-Sans', '-fill', '#edf5fa', '-annotate', '+20+11', description, ')'])
    cmd.extend(['+append', '-strip', '-sampling-factor', '4:2:0', '-quality', '92',
                '-define', 'jpeg:extent=132KB', args.out/f'GripReview-{args.driver}.jpg'])
    subprocess.run(cmd, cwd=folder, check=True)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('exe', 'data', 'utug', 'phone', 'out'):
        cli.add_argument(key, type=Path)
    cli.add_argument('--panels', type=Path, required=True, help='Каталог панелей ВАЗ-2114 из Coachwork/3')
    cli.add_argument('--actor', choices=NAMES, default='hero', dest='driver', help='Водитель')
    cli.add_argument('--tick', type=int, default=55)
    cli.add_argument('--samples', type=int, default=2)
    cli.add_argument('--video', action='store_true', help='Проверочный поворот с неподвижной камерой')
    options = cli.parse_args()
    options.actor = 'utug' if options.driver == 'hero' else 'hero'
    options.result = 'caught'
    options.out = options.out.resolve()
    options.out.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=options.out) as temp:
        review(options, Path(temp))
        if not options.video:
            board(options, Path(temp))
