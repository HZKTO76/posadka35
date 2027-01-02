"""№92. Диагностический портрет на стыке сцен. Из unreal/:
c++ -std=c++20 -O1 -ISource/Posadka35 Tests/TermsBlendView.cpp -o export
PYTHONPATH=../tools/unreal python -B Tests/TermsBlendView.py ./export DATA UTUG Face.jpg
Требуются bpy 4.3, FFmpeg и DejaVu Sans.
"""
import argparse
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import bpy

from FaceStage.ReleaseView import Source, aim, apply, meshes, studio


def render(args):
    scene = studio(args.samples, True)
    scene.render.resolution_x, scene.render.resolution_y = 414, 346
    scene.camera.data.lens = 104.
    focus = (.185, .036, 1.598)
    aim(scene.camera, (.744, .057, 1.602), focus)
    for obj in scene.objects:
        if obj.type == 'LIGHT':
            aim(obj, obj.location, focus)
    parts = meshes(Source(args.utug, 'utug'))
    size = 4 + 24*sum(n for _, n in parts)
    raw = subprocess.check_output([args.export.resolve(), args.data, args.utug])
    if len(raw) != 4*size:
        raise ValueError('Ожидались четыре кадра WALK')
    args.out.parent.mkdir(exist_ok=True, parents=True)
    with TemporaryDirectory(dir=args.out.parent) as folder:
        for i in range(4):
            apply(parts, raw[i*size:(i+1)*size])
            scene.render.filepath = str(Path(folder).resolve()/f'{i}.png')
            bpy.ops.render.render(write_still=True)
        filters = ['tile=2x2:padding=4:color=0x101c28', 'pad=iw:ih+90:0:48:0x101c28']
        for x, y, size_px, color, title in (
                (17, 13, 21, '0xffc589', 'До'), ('w/2+19', 13, 21, '0x78e1c5', 'После'),
                (18, 65, 17, 'white', '0 мс'), (18, 415, 17, 'white', '140 мс'),
                (17, 'h-30', 17, 'white', '№92    /    Утюг    ·    Из автозака на дорогу'),
                ('w-tw-17', 'h-30', 16, '0xbad1df', 'Blender 4.3 Cycles вне UE')):
            box = ':box=1:boxcolor=0x101c28@0.92:boxborderw=7' if title.endswith('мс') else ''
            filters.append(f"drawtext=font=DejaVu Sans:fontsize={size_px}:fontcolor={color}:"
                           f"x={x}:y={y}:text='{title}'{box}")
        subprocess.run(['ffmpeg', '-loglevel', 'error', '-y', '-i', Path(folder)/'%d.png',
                        '-vf', ','.join(filters), '-frames:v', '1', '-q:v', '2', args.out], check=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ('export', 'data', 'utug', 'out'):
        parser.add_argument(arg, type=Path)
    parser.add_argument('--samples', type=int, default=20)
    render(parser.parse_args())
