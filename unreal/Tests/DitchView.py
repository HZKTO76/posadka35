"""«Минус один». Студийный ракурс ручки двери через 1,8 с и 3,15 с. Вне UE.
Из unreal/ с Blender 4.3 и скриптами из ../tools/unreal
  c++ -std=c++20 -O2 Tests/DitchFrame.cpp -o /tmp/DitchFrame
  python -B Tests/DitchView.py \
    Saved/Ditch --export /tmp/DitchFrame --car PANELS --data Content/PosadkaData
Для сборок Blender без OpenImageDenoise передать --no-denoise.
Папка PANELS содержит klassik_0.p35 … klassik_14.p35 для серийного ВАЗ-2106.
"""
import argparse
import json
from pathlib import Path
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import bpy
from mathutils import Matrix, Vector
from DuoPoseView import Source, studio
from RoofSlideView import Reader, laminate, op, point, setup


def render(args, time, filename):
    args.out.mkdir(exist_ok=True, parents=True)
    rig = args.out/'ditch.bin'
    yaw = float(subprocess.check_output([args.export.resolve(), args.data, rig, str(time)]))
    scene = setup(args.samples, -1)
    scene.render.threads = args.threads
    scene.render.resolution_x, scene.render.resolution_y = args.width, round(args.width*500/840)
    scene.cycles.max_bounces = 5
    scene.cycles.use_denoising = not args.no_denoise
    scene.world.color = (.055, .08, .13)
    scene.camera.data.lens = 46.
    # Уводим горизонт студийного пола за границу кадра.
    bpy.context.object.scale.xy = 20., 20.
    scene.camera.data.clip_start = .015
    aim = point((14., 100., 118.5))
    studio.aim(scene.camera, point((-241., 158., 184.)), aim)
    # Смотрим на контакт кромки с пальцами. Убираем полосу отражения
    # студийного света с ручки и даём отдельный боковой свет на лицо.
    for lamp in list(scene.objects):
        if lamp.type == 'LIGHT':
            bpy.data.objects.remove(lamp, do_unlink=True)
    for loc, watts, size, tint in (
            ((-173., 113., 237.), 112., 1.57, (1., .79, .60)),
            ((65., -44., 253.), 179., 1.72, (.55, .73, 1.)),
            ((110., 327., 148.), 98., 1.36, (.48, .72, 1.)),
            ((-60., 303., 72.), 15., .93, (1., .40, .21))):
        key = bpy.data.lights.new('Door key', 'AREA')
        key.energy, key.size, key.color = watts, size, tint
        studio.aim(op('Door key', key), point(loc), aim)

    vehicles = json.loads((args.data/'runtime/world.json').read_bytes())['vehicles']
    spec = vehicles[1]
    if spec['body'] != 'klassik' or len(spec['wheels']) != 4:
        raise ValueError('Expected klassik body with 4 wheel mounts')
    reader = Reader(args.data)
    for i in range(15):
        panel = reader.place(str(args.car.resolve()/f'klassik_{i}'), (0., 0., 0.))
        if i == 11:
            # Оси UE и Blender отличаются знаком Y.
            pin = point((85., 80., 0.))
            panel.matrix_world = (Matrix.Translation(pin) @ Matrix.Rotation(-yaw, 4, 'Z') @
                                  Matrix.Translation(-pin))
    for wheel in spec['wheels']:
        reader.place(wheel['model'], point(wheel['position']))
    if 2 in reader.materials and reader.rows[2]['type'] == 'Glass':
        laminate(reader.materials[2], reader.rows[2]['opacity'])
    studio.hero_preview.place(Source(args.data, 'hero'), rig, Vector((0., 0., 0.)),
                              Matrix.Identity(3), (0., 0., 0., 0.), op)
    scene.render.filepath = str((args.out/filename).resolve())
    bpy.ops.render.render(write_still=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('out', type=Path)
    parser.add_argument('--data', type=Path, default=Path('Content/PosadkaData'))
    parser.add_argument('--export', type=Path, default=Path('DitchFrame'))
    parser.add_argument('--car', type=Path, required=True)
    parser.add_argument('--samples', type=int, default=24)
    parser.add_argument('--threads', type=int, default=3)
    parser.add_argument('--width', type=int, default=840)
    parser.add_argument('--no-denoise', action='store_true')
    parser.add_argument('--fps', type=int, choices=range(1, 61),
                        help='Render four seconds of the successful take from one fixed camera')
    args = parser.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else sys.argv[1:])
    if args.fps:
        for frame in range(4 * args.fps):
            render(args, frame / args.fps, f'latch-{frame:03d}.png')
    else:
        render(args, 1.8, 'Ditch.png')
        render(args, 3.15, 'DitchOpen.png')
