"""Сгиб больших пальцев на ободе ВАЗ-2114, Blender 4.3 вне UE.
python Tests/ThumbView.py AFTER DATA UTUG phone.p35 OUT --panels BAKED/3 --before BEFORE --actor hero
Для JPEG нужна роль transfer в обоих StationExchange, для --video нужна роль solo, для --returning нужна release.
"""
import argparse
from math import cos, pi
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import bpy
from mathutils import Matrix
from TransferView import AXIS, PIVOT, Cockpit, NAMES, aim, point


def turn(car, steer):
    rotation = Matrix.Rotation(3.2*steer, 4, AXIS)
    car.wheel.matrix_world = Matrix.Translation(PIVOT) @ rotation @ Matrix.Translation(-PIVOT) @ car.rest


def board(args, folder):
    car = Cockpit(args, folder)
    scene = bpy.context.scene
    scene.render.resolution_x, scene.render.resolution_y = 560, 272
    scene.camera.data.lens = 25.5
    aim(scene.camera, point((-21., -36., 113.)), point((10., -36., 99.)))
    cmd = ['convert', '-background', '#101c28', '-pointsize', '19']
    for row, steer in enumerate((.12, .23, -.23)):
        # Угол на входе StationExchange. Сам обод поворачивается в 3,2 раза
        # сильнее. Оба снимка используют одно положение обода и один такт.
        turn(car, steer)
        title = f'{NAMES[args.driver]}   /   Вход {steer:+.2f} рад'.replace('.', ',')
        cmd.append('(')
        for col, (exe, label, text) in enumerate(((args.before, 'До', title),
                                                  (args.exe, 'После', 'Blender 4.3 Cycles вне UE'))):
            # Меняем только бинарник. Камера, свет, материалы и seed остаются
            # в той же сцене даже при смене версии позы.
            car.command[0] = exe.resolve()
            car.driver_pose('transfer', [str(steer)])
            bpy.ops.render.render(write_still=True)
            path = folder/f'{row}-{col}.png'
            car.frame.replace(path)
            cmd.extend(['(', path, '+repage', '-gravity', 'north', '-splice', '0x40',
                        '-gravity', 'northwest', '-font', 'DejaVu-Sans-Bold', '-fill', '#ffcf95',
                        '-annotate', '+16+8', label, '-gravity', 'northeast',
                        '-font', 'DejaVu-Sans', '-fill', '#edf5fa', '-annotate', '+16+8', text, ')'])
        cmd.extend(['+append', ')'])
    cmd.extend(['-append', '-strip', '-sampling-factor', '4:2:0', '-quality', '92',
                '-define', 'jpeg:extent=132KB', args.out/f'ThumbView-{args.driver}.jpg'])
    subprocess.run(cmd, check=True)


def histories():
    # Шаг истории 1/120 с. В первом и последнем кадре руль в нейтрали,
    # на 0,8 с колонка достигает −45°. Возврат просчитываем заново.
    history = []
    for tick in range(192):
        phase = min(1., abs(tick - 96)/90.)
        steer = -pi/4/3.2 * (.5 + .5*cos(pi*phase))
        history.append(str(steer))
        if tick % 6 == 0:
            yield steer, history.copy()


def returns(actor):
    # Повторяем второй манёвр StationLeverClear --return. Показаны
    # последние 24 такта до нулевого веса и ещё 40 тактов после.
    peak, stop = -1.984, -.70
    history = []
    back = 120*(.59 if actor == 'utug' else .53)
    for start, end in ((0., peak), (peak, stop), (stop, stop)):
        for tick in range(1, 41):
            history.extend(('1', str((start+(end-start)*tick/40)/3.2)))
    for tick in range(64):
        history.extend((str(max(0., (24-tick)/back)), str(stop/3.2)))
        if tick % 2 == 0:
            yield stop/3.2, history.copy()


def movie(args, folder):
    car = Cockpit(args, folder)
    scene = bpy.context.scene
    scene.render.resolution_x, scene.render.resolution_y = 384, 300
    scene.camera.data.lens = 24.
    aim(scene.camera, point((-20., -37., 107.)), point((10., -46., 92.)))
    caption = 'Возврат, скорость 1/3' if args.returning else 'Ручник поднят'
    if args.returning:
        scene.camera.data.lens = 20.
        aim(scene.camera, point((-22., -36., 111.)), point((10., -36., 99.)))
    filters = ("tile=2x1,pad=iw:ih+34:0:34:0x101c28,"
               "drawtext=font='DejaVu Sans':fontsize=17:fontcolor=white:x=14:y=7:text='До',"
               "drawtext=font='DejaVu Sans':fontsize=15:fontcolor=0xffcf95:x=w/2-tw-14:y=8:"
               f"text='{NAMES[args.driver]}   /   {caption}',"
               "drawtext=font='DejaVu Sans':fontsize=17:fontcolor=white:x=w/2+14:y=7:text='После',"
               "drawtext=font='DejaVu Sans':fontsize=15:fontcolor=0xffcf95:x=w-tw-14:y=8:"
               "text='Blender 4.3 Cycles вне UE'")
    preview = folder/'solo.mp4'
    cmd = ['ffmpeg', '-loglevel', 'error', '-f', 'image2pipe', '-framerate', '40',
           '-vcodec', 'png', '-i', 'pipe:0', '-vf', filters, '-an', '-r', '20',
           '-c:v', 'libx264', '-pix_fmt', 'yuv420p', '-threads', '2', '-crf', '23',
           '-movflags', '+faststart', preview]
    with subprocess.Popen(cmd, stdin=subprocess.PIPE) as proc:
        poses = returns(args.driver) if args.returning else histories()
        for steer, history in poses:
            turn(car, steer)
            for col, exe in enumerate((args.before, args.exe)):
                car.command[0] = exe.resolve()
                changed = car.driver_pose('release' if args.returning else 'solo', history)
                if not col or changed:
                    bpy.ops.render.render(write_still=True)
                proc.stdin.write(car.frame.read_bytes())
    if proc.returncode:
        raise subprocess.CalledProcessError(proc.returncode, cmd)
    name = 'Return' if args.returning else 'ThumbView'
    preview.replace(args.out/f'{name}-{args.driver}.mp4')


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('exe', 'data', 'utug', 'phone', 'out'):
        cli.add_argument(key, type=Path)
    cli.add_argument('--before', type=Path, required=True, help='Предыдущий StationExchange')
    cli.add_argument('--panels', type=Path, required=True, help='Панели ВАЗ-2114 из Coachwork/3')
    cli.add_argument('--actor', choices=NAMES, default='hero', dest='driver', help='Водитель')
    cli.add_argument('--tick', type=int, default=55)
    cli.add_argument('--samples', type=int, default=3)
    modes = cli.add_mutually_exclusive_group()
    modes.add_argument('--returning', action='store_true', help='Замедленный возврат руки с рычага')
    modes.add_argument('--video', action='store_true', help='Контрруление левой рукой при поднятом ручнике')
    options = cli.parse_args()
    options.video |= options.returning
    options.out = options.out.resolve()
    options.out.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=options.out) as temp:
        action = movie if options.video else board
        action(options, Path(temp))
