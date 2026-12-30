"""№20. Предметная проверка из P35M и C++ в Blender Cycles, вне UE.
Из unreal/ после RestoreData. Blender 4.3 с NumPy и Pillow, ffmpeg с x264/AAC,
DejaVu Sans. Студийные свет и фон, движение ручки, створки и камеры по CSV.

    c++ -std=c++20 -O2 Tests/SmokeGate.cpp -o Saved/SmokeGate
    Saved/SmokeGate Saved/Gate
    bash Tests/SmokeSound.sh Saved/SmokeSound
    blender -b --factory-startup -t 3 --python-exit-code 1 -P Tests/SmokeClip.py -- \
        Content/PosadkaData Saved/Gate Saved/SmokeSound/SmokeSound

Также запускается из python3 -B с bpy вместо blender, без его ключей и --.
"""
import argparse
import csv
import io
from math import radians
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

import bpy
from mathutils import Matrix
import numpy as np
from PIL import Image, ImageDraw, ImageFont

sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.path.insert(0, str(Path(__file__).resolve().parents[2]/'tools/unreal'))
from preview import point
from RiverView import render

W, H = 640, 360
FPS, RATE = 30, 48000
END = 5*FPS


def take(out):
    with (out/'smoke-shot.csv').open(encoding='utf8', newline='') as stream:
        rows = list(csv.DictReader(stream))
    assert len(rows) == 94
    for i, row in enumerate(rows):
        assert abs(float(row['t'])-i/FPS) < 1.e-5
        assert row['step'] == ('listen' if i < 36 else 'hold' if i < 69 else 'swing')
    assert float(rows[63]['roll']) == -26. and float(rows[-1]['angle']) == -98.
    return rows


def view(row, prefix):
    return point([float(row[prefix+k]) for k in 'xyz'])


def setup(args):
    files = [args.props/(name+'.p35') for name in ('posts', 'bare', 'grip')]
    _, panel, grip = render(args.data, None, files, eye=(395., 154., 197.),
                            target=(0., 0., 92.), samples=args.samples, threads=args.threads)
    scene = bpy.context.scene
    scene.render.resolution_x, scene.render.resolution_y = W, H
    scene.render.use_persistent_data = True
    bpy.data.objects['Backdrop'].scale = (3., 3., 1.)
    scene.render.image_settings.quality = 96
    scene.cycles.max_bounces = 2
    scene.cycles.use_denoising = False
    # Свет тёплого окна с одной стороны и холодного проезда с другой.
    scene.world.color = (.025, .046, .096)
    lamps = [obj for obj in scene.objects if obj.type == 'LIGHT']
    for obj, source, target, color, power, dimensions in zip(
            lamps, [(112, -152, 224), (165, 204, 171), (-76, -92, 265)],
            [(0, 24, 90), (0, 38, 95), (67, 0, 75)],
            [(1., .28, .078), (.34, .61, 1.), (1., .32, .096)],
            [133., 176., 152.], [(.62, 1.1), (1.2, .92), (.65, 1.2)]):
        obj.location = point(source)
        obj.rotation_euler = (point(target)-obj.location).to_track_quat('-Z', 'Y').to_euler()
        obj.data.size, obj.data.size_y = dimensions
        obj.data.energy, obj.data.color = power, color
    return scene, panel, grip


def frames(args, rows, tmp):
    scene, panel, grip = setup(args)
    file = tmp/'frame.jpg'
    scene.render.filepath = str(file)
    cache = {}
    for row in rows+[None]:
        if row is None:
            # Дополнительный общий план открытой калитки после игровой камеры.
            scene.camera.location = point((354., 175., 169.))
            scene.camera.rotation_euler = (point((28., -6., 90.))-scene.camera.location).to_track_quat('-Z', 'Y').to_euler()
            scene.camera.data.angle = radians(56.)
            bpy.ops.render.render(write_still=True)
            yield file.read_bytes()
            return
        # Объекты preview уже отражены по Y. Вращение X имеет знак Roll UE.
        hinge = Matrix.Translation(point((0., -56., 0.)))
        panel.matrix_world = hinge @ Matrix.Rotation(-radians(float(row['angle'])), 4, 'Z')
        axis = Matrix.Translation(point((0., 106., 100.)))
        grip.matrix_world = panel.matrix_world @ axis @ Matrix.Rotation(radians(float(row['roll'])), 4, 'X')
        scene.camera.location = view(row, '')
        direction = view(row, 'f')-scene.camera.location
        scene.camera.rotation_euler = direction.to_track_quat('-Z', 'Y').to_euler()
        scene.camera.data.angle = radians(float(row['fov']))
        key = tuple(value for k, value in row.items() if k not in ('t', 'step'))
        if key not in cache:
            bpy.ops.render.render(write_still=True)
            cache[key] = file.read_bytes()
        yield cache[key]


def options():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('data', type=Path)
    parser.add_argument('props', type=Path)
    parser.add_argument('sound', type=Path)
    parser.add_argument('--samples', type=int, default=10)
    parser.add_argument('--threads', type=int, default=3)
    return parser.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else sys.argv[1:])


def pcm(binary, file):
    def cue(name):
        raw = subprocess.check_output([binary.resolve(), name])
        return np.frombuffer(raw, dtype='<i2').reshape(-1, 2)

    fire = cue('fire')
    mix = np.tile(fire, (2, 1))[:END*RATE//FPS].astype(np.int32)
    for frame, name in ((0, 'signal'), (69, 'signal'), (93, 'cough')):
        sample = frame*RATE//FPS
        effect = cue(name)
        mix[sample:sample+len(effect)] += effect
    peak = np.abs(mix).max()
    assert 4000 < peak < 32767
    audio = mix.astype(np.float64)
    audio[:480] *= np.linspace(0., 1., 480)[:, None]
    audio[-14400:] *= np.linspace(1., 0., 14400)[:, None]
    audio.astype('<i2').tofile(file)
    return peak


def overlay(stills):
    title = ImageFont.truetype('DejaVuSans-Bold.ttf', 15)
    copy = ImageFont.truetype('DejaVuSans.ttf', 14)
    tip = ImageFont.truetype('DejaVuSans-Bold.ttf', 17)
    mint, amber, ink = '#58dfcb', '#ffbe78', '#f2f5f6'
    image = Image.new('RGB', (W, H+100), '#0d1720')
    draw = ImageDraw.Draw(image)
    draw.text((18, 18), '20    /    ПЕПЕЛ НА РУКАВАХ', mint, title, anchor='lm')
    draw.text((W-18, 18), 'P35M   •   Blender Cycles   •   вне UE', '#c3d0db', copy, anchor='rm')
    for i in range(END):
        image.paste(Image.open(io.BytesIO(stills[i if i < 94 else -1])), (0, 36))
        draw.rectangle((0, H+36, W, H+100), '#0d1720')
        if i < 69:
            words = 'Соседка    Заело! Потяни на себя.'
            action = ('Утюг    •    Жди щелчка' if i < 14 else
                      'Зажми E и тяни засов' if i < 36 else
                      'Держи E до бирюзовой зоны' if i < 63 else 'Сейчас! Отпусти E')
            # Обычное окно 0,9–1,5 с. Отпускание через 1,1 с.
            x, y = 334, H+69
            draw.rectangle((x, y-3, x+280, y+3), '#435567')
            draw.rectangle((x+126, y-5, x+210, y+5), mint)
            cursor = x+round(max(0, i-36)*140/FPS)
            draw.rectangle((cursor-2, y-10, cursor+2, y+10), amber)
        elif i < 93:
            words, action = 'Утюг    Отойдите, я открою!', 'Дождись открытия калитки'
        else:
            words, action = 'Утюг    •    Проводи соседку', 'Иди вдоль ограды на пару шагов впереди'
        draw.text((18, H+54), words, ink, copy, anchor='lm')
        draw.text((18, H+80), action, amber, tip, anchor='lm')
        yield image.tobytes()


def export(args):
    rows = take(args.props)
    output = args.props/'Smoke.mp4'
    with TemporaryDirectory() as temp:
        tmp = Path(temp)
        audio = tmp/'mix.raw'
        peak = pcm(args.sound, audio)
        stills = list(frames(args, rows, tmp))
        assert len(stills) == 95
        for quality in (23, 26, 29, 32):
            cmd = ['ffmpeg', '-v', 'error', '-y', '-f', 'rawvideo', '-pixel_format', 'rgb24',
                   '-video_size', f'{W}x{H+100}', '-framerate', str(FPS), '-i', 'pipe:0',
                   '-f', 's16le', '-ar', str(RATE), '-ac', '2', '-i', str(audio),
                   '-vf', 'hqdn3d=3:2:3:2', '-pix_fmt', 'yuv420p', '-threads', '2',
                   '-c:v', 'libx264', '-preset', 'medium', '-crf', str(quality),
                   '-c:a', 'aac', '-ar', '32000', '-b:a', '56k', '-movflags', '+faststart', str(output)]
            with subprocess.Popen(cmd, stdin=subprocess.PIPE) as process:
                for pixels in overlay(stills):
                    process.stdin.write(pixels)
            if process.returncode:
                raise subprocess.CalledProcessError(process.returncode, cmd)
            if output.stat().st_size <= 210000:
                break
        else:
            raise ValueError('Clip exceeds 210 KB')
    subprocess.run(['ffmpeg', '-v', 'error', '-xerror', '-i', str(output), '-f', 'null', '-'], check=True)
    print(f'{output} {output.stat().st_size} bytes, {END} frames, peak {peak}, CRF {quality}')


if __name__ == '__main__':
    export(options())
