"""ВАЗ-2114 изнутри. Перенос правой руки водителя с руля на ручник.
Из unreal/ с bpy 4.3, ImageMagick, DejaVu Sans и ffmpeg для ролика
python Tests/LeverView.py EXE DATA UTUG phone.p35 OUT --panels BAKED/3 --actor hero --samples 2
"""
import argparse
from math import ceil
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import bpy
from mathutils import Matrix, Vector
import numpy as np
from StationExchange import NAMES, Source, aim, hero_preview, obj, point, stage

# Координаты кузова в сантиметрах, над местом пассажира.
EYE, TARGET, LENS = (4., 27., 125.), (-15., -22., 67.), 24.5
FPS = 20


def weights(driver):
    # Входной вес StationReaction.Hand. Саму траекторию строит код игры.
    reach, back = (.40, .53) if driver == 'hero' else (.43, .59)
    release = reach + .25
    for tick in range(ceil((release + back)*FPS) + 1):
        t = tick/FPS
        yield max(0., min(t/reach, 1., 1. - (t-release)/back))


def render(args, folder, pipe=None):
    scene, phone = stage(args)
    phone.hide_render = True
    scene.render.use_persistent_data = True
    scene.render.resolution_x, scene.render.resolution_y = (396, 352) if args.video else (720, 640)
    scene.camera.data.lens = LENS
    aim(scene.camera, point(EYE), point(TARGET))
    for offset, tint, size in (((9., 17., 101.), (.89, .95, 1.), .26),
                               ((-43., -2., 99.), (1., .75, .56), .25)):
        lamp = obj('Key', bpy.data.lights.new('Key', type='AREA'))
        lamp.data.energy, lamp.data.color, lamp.data.size = 2.5, tint, size
        aim(lamp, point(offset), point((-22., -21., 60.)))

    # Фиксируем фазу диалога и ракурс. В EXE передаётся имя пассажира.
    pose = folder/'pose.bin'
    before = folder/'wheel.png'
    after = folder/'lever.png'
    command = [args.exe.resolve(), args.data, args.utug, pose, args.actor,
               'caught', 'after', str(args.tick), 'lever']
    previous = None
    for weight in (weights(args.driver) if args.video else (0., 1.)):
        if weight != previous:
            subprocess.check_output([*command, str(weight)])
            raw = pose.read_bytes()
            hero = args.driver == 'hero'
            if raw[:4] != (b'CAR1' if hero else b'WALK'):
                raise ValueError(f'Unexpected driver stream for {args.driver}')
            if previous is None:
                source = Source(args.data if hero else args.utug, args.driver)
                shift = Vector((.24, -.36, -.245)) if hero else Vector()
                hero_preview.place(source, pose, shift, Matrix.Identity(3), (0., 0., 0., 0.),
                                   lambda layer, mesh: obj(args.driver+'_'+layer, mesh))
                # На P35H часть шеи в слое Face привязана к плечу.
                layers = [scene.objects[args.driver+'_'+name].data for name in ('Body', 'Face')]
                count = sum(len(layer.vertices) for layer in layers)
                first = raw
            else:
                if raw[4+count*24:] != first[4+count*24:]:
                    raise ValueError('Layers after the neck changed between poses')
                if weight == 1. and first == raw:
                    raise ValueError('No difference between wheel and lever')
                start = 4
                for layer in layers:
                    size = len(layer.vertices)
                    values = np.frombuffer(raw, '<f4', size*6, offset=start).reshape(size, 6)
                    layer.vertices.foreach_set('co', (values[:, :3]*hero_preview.AXIS*.01).ravel())
                    layer.update()
                    layer.normals_split_custom_set_from_vertices(values[:, 3:]*hero_preview.AXIS)
                    layer.update()
                    start += size*24
            frame = before if previous is None else after
            scene.render.filepath = str(frame)
            bpy.ops.render.render(write_still=True)
            previous = weight
        if pipe is not None:
            # Предыдущий хват не реагировал на ручник. Неподвижный кадр
            # слева и выдержку справа используем повторно без нового рендера.
            pipe.write(before.read_bytes())
            pipe.write(frame.read_bytes())


def movie(args, folder):
    filters = ("tile=2x1,pad=iw:ih+34:0:34:0x101c28,"
               "drawtext=font='DejaVu Sans':fontsize=17:fontcolor=white:x=14:y=7:text='До',"
               "drawtext=font='DejaVu Sans':fontsize=15:fontcolor=0xffcf95:x=w/2-tw-14:y=8:"
               f"text='{NAMES[args.driver]}   /   ВАЗ-2114',"
               "drawtext=font='DejaVu Sans':fontsize=17:fontcolor=white:x=w/2+14:y=7:text='После',"
               "drawtext=font='DejaVu Sans':fontsize=15:fontcolor=0xffcf95:x=w-tw-14:y=8:"
               "text='Blender 4.3 Cycles вне UE'")
    preview = folder/'lever.mp4'
    cmd = ['ffmpeg', '-loglevel', 'error', '-f', 'image2pipe', '-framerate', str(2*FPS),
           '-vcodec', 'png', '-i', 'pipe:0', '-vf', filters, '-an', '-r', str(FPS),
           '-c:v', 'libx264', '-pix_fmt', 'yuv420p', '-threads', '2', '-crf', '23',
           '-movflags', '+faststart', preview]
    with subprocess.Popen(cmd, stdin=subprocess.PIPE) as proc:
        render(args, folder, proc.stdin)
    if proc.returncode:
        raise subprocess.CalledProcessError(proc.returncode, cmd)
    preview.replace(args.out/f'LeverView-{args.driver}.mp4')


def board(args, folder):
    title = f'{NAMES[args.driver]}   /   ВАЗ-2114   /   Ручник'
    cmd = ['convert', '-background', '#101c28', '-pointsize', '22']
    for file, label, description in (('wheel.png', 'До', title),
                                     ('lever.png', 'После', 'Blender 4.3 Cycles вне UE')):
        cmd.extend(['(', file, '+repage', '-gravity', 'north', '-splice', '0x50',
                    '-gravity', 'northwest', '-font', 'DejaVu-Sans-Bold', '-fill', '#ffcf95',
                    '-annotate', '+20+11', label, '-gravity', 'northeast',
                    '-font', 'DejaVu-Sans', '-fill', '#edf5fa', '-annotate', '+20+11', description, ')'])
    cmd.extend(['+append', '-strip', '-sampling-factor', '4:2:0', '-quality', '92',
                '-define', 'jpeg:extent=132KB', args.out/f'LeverView-{args.driver}.jpg'])
    subprocess.run(cmd, cwd=folder, check=True)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('exe', 'data', 'utug', 'phone', 'out'):
        cli.add_argument(key, type=Path)
    cli.add_argument('--panels', type=Path, required=True, help='Панели ВАЗ-2114 из Coachwork/3')
    cli.add_argument('--actor', choices=NAMES, default='hero', dest='driver', help='Водитель')
    cli.add_argument('--tick', type=int, default=55)
    cli.add_argument('--samples', type=int, default=2)
    cli.add_argument('--video', action='store_true', help='Нажатие, выдержка и возврат на руль')
    options = cli.parse_args()
    options.actor = 'utug' if options.driver == 'hero' else 'hero'
    options.out = options.out.resolve()
    options.out.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=options.out) as temp:
        if options.video:
            movie(options, Path(temp))
        else:
            render(options, Path(temp))
            board(options, Path(temp))
