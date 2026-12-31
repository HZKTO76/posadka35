"""Compare the same P35H in the PortraitPreview studio. Blender 4.3 + FFmpeg.
From unreal/ with bpy: python Tests/EmotionView.py DATA EmotionFrame OUT [--role hero]
"""
import argparse
import csv
import json
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

import bpy
from mathutils import Matrix, Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))
from PortraitPreview import HEAD, STUDIO, VIEWS, aim, digest, hero_preview, obj

POSES = dict(before='До', neutral='После   /   Покой', smile='Улыбка', concern='Тревога', line='Реплика')
WIDTH, HEIGHT = 324, 396


def sheet(out, role, poses, impact):
    hero = 'Утюг' if role == 'utug' else 'Царёв'
    if 'shawarma' in poses:
        hero += '   /   У «Кубены»   /   ' + ('Ничоси! Это точно наш Каспер?' if role == 'utug' else 'Каспер взял две шаурмы. Одну нам.')
    if 'sleeve' in poses:
        hero += '   /   У моста   /   ' + ('Рыба моей мечты! На тринадцать?' if role == 'utug' else 'Я наш колпак из Кубены выудил!')
    if 'rush' in poses:
        hero += '   /   У вокзала   /   ' + ('До поезда полминуты. Я — скорость!' if role == 'utug' else 'Ты дату глянь. Билет на завтра.')
    if 'spell' in poses:
        hero += '   /   Днём у гаража   /   ' + ('Вжух! И у нас пневма.' if role == 'utug' else 'Домкрат верни, волшебник.')
    if 'lost' in poses or 'switch' in poses:
        hero += '   /   №58   Город слышит'
    if 'worry' in poses:
        hero += '   /   Ночью у гаража'
    if impact:
        hero += '   /   ' + ('Пассажир' if role == 'utug' else 'Водитель') + '   /   Реакция на удар'
    ff = ['ffmpeg', '-y', '-v', 'error']
    for key in poses:
        ff.extend(['-i', str(out / (key+'.png'))])
    filters = [''.join(f'[{i}:v]' for i in range(5)) + 'hstack=inputs=5,pad=iw+40:ih+116:20:74:0x10171f']
    title = hero if 'shawarma' in poses or 'spell' in poses or 'rush' in poses or 'sleeve' in poses else hero + '   /   Два ключа'
    filters.append(f"drawtext=font=DejaVu Sans:fontsize=22:fontcolor=white:x=20:y=13:text='{title}'")
    for i, label in enumerate(poses.values()):
        color = '0xB7C7D4' if not i else '0x89E5CC'
        filters.append(f"drawtext=font=DejaVu Sans:fontsize=18:fontcolor={color}:x={20+WIDTH*i}:y=47:text='{label}'")
    footer = 'Blender Cycles   /   P35H и позы C++   /   Одна камера 85 мм и общий свет   /   Вне UE'
    filters.append(f"drawtext=font=DejaVu Sans:fontsize=17:fontcolor=0xB7C7D4:x=20:y=h-29:text='{footer}'")
    subprocess.run(ff+['-filter_complex', ','.join(filters), '-frames:v', '1', '-q:v', '3',
                       str(out / (role+'.jpg'))], check=True)


def render(args):
    source = args.data.resolve()
    out = args.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    rig = source/'runtime'/(args.role+'.rig')
    _, eye, aim_at, mm, w, h = VIEWS['front']
    # Identity standing pose is taller than the old idle at 0.23 s.
    eye = (*eye[:2], eye[2]+.025)
    aim_at = (*aim_at[:2], aim_at[2]+.025)
    assert WIDTH*h == HEIGHT*w
    info = dict(blender=bpy.app.version_string, rig=digest(rig), eye=eye, target=aim_at, lens=mm,
                studio=STUDIO, samples=args.samples, seed=160, width=WIDTH, height=HEIGHT, poses={}, maps={})
    poses, reaction = POSES, {}
    if args.escape:
        if args.role == 'utug':
            poses = dict(rest='Покой', switch='Руль у меня', found='Снова погоня', clear='Оторвались', arrive='У Ромы')
            shots = [(0, 0), (10, .967), (12, .79), (13, 1.37), (14, 1.55)]
        else:
            poses = dict(rest='Покой', keys='Обещание', seen='Нас видят', lost='В зеркалах пусто', found='Снова погоня')
            shots = [(0, 0), (2, .4), (8, .8), (11, 1.19), (12, .383)]
        info['escape'] = dict(zip(poses, shots))
    if args.bridge:
        poses = dict(sleeve='0,75 с', catch='3,45 с', rim='4,9 с', grin='5,4 с', end='5,99 с')
        info['times'] = dict(zip(poses, (.75, 3.45, 4.9, 5.4, 5.99)))
    if args.ticket:
        poses = {'rush': '1,65 с', 'read': '2,5 с', 'date': '4,0 с', 'grin': '5,3 с', 'end': '5,99 с'}
        info['times'] = dict(zip(poses, (1.65, 2.5, 4., 5.3, 5.99)))
    if args.jack:
        poses = {'spell': '1,1 с', 'look': '1,8 с', 'answer': '3,6 с', 'grin': '5,2 с', 'end': '5,99 с'}
        info['times'] = dict(zip(poses, (1.1, 1.8, 3.6, 5.2, 5.99)))
    if args.shop:
        poses = {'shawarma': '1,2 с', 'pause': '2,5 с', 'answer': '3,8 с', 'grin': '4,7 с', 'end': '5,4 с'}
        info['times'] = dict(zip(poses, (1.2, 2.5, 3.8, 4.7, 5.4)))
    if args.street:
        poses = {'clock1': 'Вокзал   /   3,4 с', 'clock2': 'Вокзал   /   5,3 с',
                 'rain1': 'Дождь   /   1,1 с', 'rain2': 'Дождь   /   3,5 с', 'rain3': 'Дождь   /   4,9 с'}
        info['times'] = dict(zip(poses, (3.4, 5.3, 1.1, 3.5, 4.9)))
    if args.garage_previous:
        poses = {'before': 'До   /   1,1 с', 'ask': 'После   /   1,1 с', 'worry': 'Пауза   /   2,8 с',
                 'reply': 'Ответ   /   4,9 с', 'rest': 'Покой   /   5,99 с'}
        info['previous'] = digest(args.garage_previous)
        info['times'] = dict(zip(poses, (1.1, 1.1, 2.8, 4.9, 5.99)))
    if args.take:
        poses = {f'{i:03d}': i for i in range(100)}
        info['gait'] = digest(args.take)
    if args.impact:
        poses = {'0': 'Удар', '10': '+83 мс', '18': '+150 мс', '36': '+300 мс', '180': '+1,5 с'}
        with args.impact.open(encoding='utf8') as stream:
            for row in csv.DictReader(stream):
                if row['role'] == args.role:
                    reaction[row['tick']] = ' '.join(row[k] for k in ('tension', 'brow', 'squint'))
        assert reaction.keys() == poses.keys() and not args.previous
        info['impact'] = digest(args.impact)
    with TemporaryDirectory(dir=out) as job:
        root = Path(job)
        (root/'runtime').mkdir()
        (root/'hero').mkdir()
        # Alias only for the read-only studio importer. No writes into PosadkaData.
        (root/'runtime/hero.rig').symlink_to(rig)
        for name in ('face', 'face_n', 'face_r', 'body', 'body_n'):
            image = source/args.role/(name+'.png')
            (root/'hero'/image.name).symlink_to(image)
            info['maps'][image.name] = digest(image)

        bpy.ops.wm.read_factory_settings(use_empty=True)
        scene = bpy.context.scene
        scene.render.engine = 'CYCLES'
        scene.cycles.samples = args.samples
        scene.cycles.seed = info['seed']
        scene.cycles.use_denoising = True
        scene.render.threads_mode = 'FIXED'
        scene.render.threads = args.threads
        scene.render.resolution_x, scene.render.resolution_y = WIDTH, HEIGHT
        scene.render.resolution_percentage = 100
        scene.render.image_settings.file_format = 'PNG'
        scene.render.image_settings.color_mode = 'RGB'
        scene.world = bpy.data.worlds.new('Studio')
        scene.world.color = (.105, .128, .16)
        for xyz, power, tint, size in STUDIO:
            light = obj('Softbox', bpy.data.lights.new('area', type='AREA'))
            light.data.energy, light.data.color, light.data.size = power, tint, size
            aim(light, Vector(HEAD)+Vector(xyz), HEAD)
        scene.camera = obj('Camera', bpy.data.cameras.new('Camera'))
        aim(scene.camera, eye, aim_at)
        scene.camera.data.lens = mm
        keep = set(scene.objects)
        pose = root/'face.bin'
        for key in poses:
            # For comparisons with a previous build, request its resting
            # in-game expression instead of bypassing its facial controls.
            previous = key == 'before' and args.previous
            exe = args.previous if previous else args.frame
            expression = 'impact' if reaction else ('neutral' if previous else key)
            if args.garage_previous:
                exe = args.garage_previous if key == 'before' else args.frame
                expression = 'garage'
            if args.bridge:
                expression = 'bridge-catch'
            if args.ticket:
                expression = 'station-ticket'
            if args.jack:
                expression = 'garage-jack'
            if args.shop:
                expression = 'shop-treat'
            if args.street:
                expression = 'station-clock' if key.startswith('clock') else 'wet-shoes'
            cmd = [exe.resolve(), rig, args.role, 'take' if args.take else expression, pose]
            if args.take:
                cmd.append(args.take)
            arg = key if args.take else reaction.get(key)
            if args.garage_previous or args.street or args.shop or args.jack or args.ticket or args.bridge:
                arg = str(info['times'][key])
            if args.escape:
                cmd[3] = 'escape'
                arg = '%d %g' % info['escape'][key]
            result = subprocess.check_output(cmd, text=True, input=arg)
            hero_preview.place(root, pose, Vector((0, 0, 0)), Matrix.Identity(3), (0, 0, 0, 0), obj)
            assert 'Glasses' not in bpy.data.objects
            dest = out/(key+'.png')
            scene.render.filepath = str(dest)
            bpy.ops.render.render(write_still=True)
            info['poses'][key] = dict(pose=digest(pose), frame=digest(dest),
                                      max_mm=float(result.strip().split(',')[-1]))
            for item in set(scene.objects)-keep:
                bpy.data.objects.remove(item, do_unlink=True)
            bpy.data.orphans_purge(do_recursive=True)
    if args.previous:
        info['previous'] = digest(args.previous)
    if args.take:
        if len({p['pose'] for p in info['poses'].values()}) < 70:
            raise ValueError('Frozen actor during the reply')
        name = 'Утюг' if args.role == 'utug' else 'Царёв'
        filters = ('pad=iw:ih+64:0:32:0x10171f,'
                   f"drawtext=font=DejaVu Sans:fontsize=16:fontcolor=white:x=10:y=6:text='{name}    /    На спор   ·   2–7 с',"
                   "drawtext=font=DejaVu Sans:fontsize=14:fontcolor=0x89e5cc:x=10:y=h-23:"
                   "text='Студия    /    Blender Cycles вне UE'")
        subprocess.run(['ffmpeg', '-y', '-v', 'error', '-framerate', '20', '-i', '%03d.png',
                        '-frames:v', '100', '-vf', filters, '-an', '-c:v', 'libx264', '-crf', '22',
                        '-preset', 'slow', '-pix_fmt', 'yuv420p', '-movflags', '+faststart',
                        args.role+'.mp4'], cwd=out, check=True)
    elif reaction:
        assert info['poses']['0']['pose'] == info['poses']['180']['pose']
        assert info['poses']['18']['pose'] != info['poses']['36']['pose']
    elif args.bridge and args.role == 'utug':
        # Утюг вначале слушает Царёва и возвращается в тот же покой в конце.
        data = info['poses']
        assert data['sleeve']['pose'] == data['end']['pose']
        assert len({row['pose'] for row in data.values()}) == 4
    elif len({row['pose'] for row in info['poses'].values()}) != 5:
        raise ValueError('Unexpected number of distinct expressions')
    if not args.take:
        sheet(out, args.role, poses, reaction)
    (out/'studio.json').write_text(json.dumps(info, indent=2)+'\n')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ('data', 'frame', 'out'):
        parser.add_argument(arg, type=Path)
    parser.add_argument('--role', choices=('utug', 'hero'), default='utug')
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--previous', type=Path)
    mode.add_argument('--garage-previous', type=Path, help='Same garage line with the previous facial timing')
    mode.add_argument('--escape', action='store_true', help='Driver reactions during mission 58')
    mode.add_argument('--bridge', action='store_true', help='Free roam at the bridge after switching to Tsarev')
    mode.add_argument('--ticket', action='store_true', help='Free roam at the station after switching to Utug')
    mode.add_argument('--jack', action='store_true', help='Free roam near the garage after switching to Utug')
    mode.add_argument('--shop', action='store_true', help='Free roam at the Kubena shop')
    mode.add_argument('--street', action='store_true', help='Two encounters in free roam after switching to Tsarev')
    mode.add_argument('--take', type=Path, help='hero.gait for the studio performance of On The Bet')
    mode.add_argument('--impact', type=Path, help='Impact.csv from the RoadFace test')
    parser.add_argument('--samples', type=int, default=12)
    parser.add_argument('--threads', type=int, default=4)
    render(parser.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else None))
