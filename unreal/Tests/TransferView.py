"""Проверка перехвата на ВАЗ-2114 с места водителя, Blender 4.3 вне UE.
python Tests/TransferView.py EXE DATA UTUG phone.p35 OUT --panels BAKED/3 --actor hero [--video]
Нужны bpy 4.3, ImageMagick, DejaVu Sans и ffmpeg для ролика.
"""
import argparse
from math import cos, pi, sin
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import bpy
from mathutils import Matrix, Vector
import numpy as np
from StationExchange import NAMES, Source, aim, hero_preview, obj, point, stage

PIVOT = point((10., -36., 87.5))
AXIS = Vector((cos(.42), 0., sin(.42)))
MAX_STEER = .74
FPS, QUARTER = 20, 14


class Cockpit:
    def __init__(self, args, folder):
        scene, phone = stage(args)
        phone.hide_render = True
        scene.render.use_persistent_data = True
        width, height = (392, 280) if args.video else (616, 440)
        scene.render.resolution_x, scene.render.resolution_y = width, height
        scene.camera.data.clip_start = .085
        scene.camera.data.lens = 19.5
        aim(scene.camera, point((-24., -36., 111.)), point((10., -36., 90.)))
        for offset, power, tint, size in (((-17., -50., 116.), 1.2, (.89, .95, 1.), .29),
                                          ((-2., -7., 91.), 1.05, (1., .75, .56), .22),
                                          ((-9., -45., 70.), .42, (1., .85, .7), .20)):
            lamp = obj('Key', bpy.data.lights.new('Key', type='AREA'))
            lamp.data.energy, lamp.data.color, lamp.data.size = power, tint, size
            aim(lamp, point(offset), PIVOT)
        bpy.context.view_layer.update()
        self.wheel = scene.objects['saray_steering']
        self.rest = self.wheel.matrix_world.copy()
        proj = scene.camera.calc_matrix_camera(bpy.context.evaluated_depsgraph_get(), x=width, y=height)
        self.view = proj @ scene.camera.matrix_world.inverted()
        self.xyz = np.empty((len(self.wheel.data.vertices), 3), np.float32)
        self.wheel.data.vertices.foreach_get('co', self.xyz.ravel())
        self.frame = folder/'turn.png'
        scene.render.filepath = str(self.frame)
        self.pose = folder/'pose.bin'
        self.driver = args.driver
        self.hero = self.driver == 'hero'
        self.source = Source(args.data if self.hero else args.utug, self.driver)
        # Аргумент EXE задаёт пассажира. В CLI проверки выбран водитель.
        passenger = 'utug' if self.hero else 'hero'
        self.command = [args.exe.resolve(), args.data, args.utug, self.pose,
                        passenger, 'caught', 'after', str(args.tick)]
        self.previous = None

    def driver_pose(self, role, angles):
        subprocess.check_output([*self.command, role, *angles])
        raw = self.pose.read_bytes()
        if raw[:4] != (b'CAR1' if self.hero else b'WALK'):
            raise ValueError(f'Unexpected {role} stream for {self.driver}')
        if self.previous is None:
            self.layers = []
            shift = Vector((.24, -.36, -.245)) if self.hero else Vector()
            def place(layer, mesh):
                self.layers.append(mesh)
                return obj(self.driver+'_'+layer, mesh)
            hero_preview.place(self.source, self.pose, shift, Matrix.Identity(3), (0., 0., 0., 0.), place)
        else:
            # От поворота зависят и плечи, и голова. Обновляем каждый
            # изменившийся слой, сохраняя исходные UV и материалы.
            start = 4
            for mesh in self.layers:
                count = len(mesh.vertices)
                end = start + 24*count
                if self.previous[start:end] != raw[start:end]:
                    values = np.frombuffer(raw, '<f4', count*6, offset=start).reshape(count, 6)
                    mesh.vertices.foreach_set('co', (values[:, :3]*hero_preview.AXIS*.01).ravel())
                    mesh.update()
                    mesh.normals_split_custom_set_from_vertices(values[:, 3:]*hero_preview.AXIS)
                    mesh.update()
                start = end
        self.pose.unlink()
        changed = self.previous != raw
        self.previous = raw
        return changed

    def pair(self, steer, history=None):
        # Как в GripReview, перевод оси UE в систему Blender меняет знак
        # вращения обода. Для обеих поз передаём один и тот же вход в рад.
        rotation = Matrix.Rotation(3.2*steer, 4, AXIS)
        self.wheel.matrix_world = Matrix.Translation(PIVOT) @ rotation @ Matrix.Translation(-PIVOT) @ self.rest
        view = np.asarray(self.view @ self.wheel.matrix_world)
        clip = self.xyz @ view[:, :3].T + view[:, 3]
        if (clip[:, 3] <= 0).any() or (np.abs(clip[:, :2]) >= clip[:, 3:]).any():
            raise ValueError(f'Wheel outside the shot at {steer}')
        frames = []
        single = [str(steer)]
        for role, angles in [('grip', single), ('track', history) if history else ('transfer', single)]:
            changed = self.driver_pose(role, angles)
            if changed or not frames:
                bpy.ops.render.render(write_still=True)
            frames.append(self.frame.read_bytes())
        return frames


def board(args, folder, car):
    cmd = ['convert', '-background', '#101c28', '-pointsize', '21']
    for index, (steer, direction) in enumerate(((.23, 'Вправо'), (-.23, 'Влево'))):
        cmd.append('(')
        descriptions = (f'{NAMES[args.driver]}   /   {direction}', 'Blender 4.3 Cycles вне UE')
        for data, label, text in zip(car.pair(steer), ('До', 'После'), descriptions, strict=True):
            path = folder/f'{index}-{label}.png'
            path.write_bytes(data)
            cmd.extend(['(', path, '+repage', '-gravity', 'north', '-splice', '0x46',
                        '-gravity', 'northwest', '-font', 'DejaVu-Sans-Bold', '-fill', '#ffcf95',
                        '-annotate', '+18+10', label, '-gravity', 'northeast',
                        '-font', 'DejaVu-Sans', '-fill', '#edf5fa', '-annotate', '+18+10', text, ')'])
        cmd.extend(['+append', ')'])
    cmd.extend(['-append', '-strip', '-sampling-factor', '4:2:0', '-quality', '92',
                '-define', 'jpeg:extent=132KB', args.out/f'TransferView-{args.driver}.jpg'])
    subprocess.run(cmd, check=True)


def movie(args, folder, car):
    filters = ("tile=2x1,pad=iw:ih+34:0:34:0x101c28,"
               "drawtext=font='DejaVu Sans':fontsize=17:fontcolor=white:x=14:y=7:text='До',"
               "drawtext=font='DejaVu Sans':fontsize=15:fontcolor=0xffcf95:x=w/2-tw-14:y=8:"
               f"text='{NAMES[args.driver]}   /   ВАЗ-2114',"
               "drawtext=font='DejaVu Sans':fontsize=17:fontcolor=white:x=w/2+14:y=7:text='После',"
               "drawtext=font='DejaVu Sans':fontsize=15:fontcolor=0xffcf95:x=w-tw-14:y=8:"
               "text='Blender 4.3 Cycles вне UE'")
    preview = folder/'turn.mp4'
    cmd = ['ffmpeg', '-loglevel', 'error', '-f', 'image2pipe', '-framerate', str(2*FPS),
           '-vcodec', 'png', '-i', 'pipe:0', '-vf', filters, '-an', '-r', str(FPS),
           '-c:v', 'libx264', '-pix_fmt', 'yuv420p', '-threads', '2', '-crf', '23',
           '-movflags', '+faststart', preview]
    # Одинаковая колонка и неподвижная камера. После правки проигрываем
    # всю историю с подшагами физики, включая обратный ход и инерцию.
    stride = 120 // FPS
    ticks = 4 * QUARTER * stride
    history = []
    with subprocess.Popen(cmd, stdin=subprocess.PIPE) as proc:
        for tick in range(ticks):
            angle = MAX_STEER*sin(2*pi*tick/ticks)
            history.append(f'{angle:.8f}')
            if tick % stride == 0:
                proc.stdin.writelines(car.pair(angle, history))
    if proc.returncode:
        raise subprocess.CalledProcessError(proc.returncode, cmd)
    preview.replace(args.out/f'TransferView-{args.driver}.mp4')


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('exe', 'data', 'utug', 'phone', 'out'):
        cli.add_argument(key, type=Path)
    cli.add_argument('--panels', type=Path, required=True, help='Панели ВАЗ-2114 из Coachwork/3')
    cli.add_argument('--actor', choices=NAMES, default='hero', dest='driver', help='Водитель')
    cli.add_argument('--tick', type=int, default=55)
    cli.add_argument('--samples', type=int, default=2)
    cli.add_argument('--video', action='store_true', help='Повороты вправо и влево')
    options = cli.parse_args()
    options.out = options.out.resolve()
    options.out.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=options.out) as temp:
        action = movie if options.video else board
        action(options, Path(temp), Cockpit(options, Path(temp)))
