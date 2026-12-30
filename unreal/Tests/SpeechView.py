"""Speech close-ups from two builds of Tests/SpeechFrame.cpp. Blender 4.3 + FFmpeg.
From unreal/: python Tests/SpeechView.py DATA UTUG BEFORE OUT [--after AFTER]
Both builds read the same two P35H rigs. No images come from the UE renderer.
"""
import argparse
import json
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

import bpy
from mathutils import Matrix, Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))
from PortraitPreview import HEAD, STUDIO, aim, digest, hero_preview, obj
from DuoPoseView import Source

ROLES = {'hero': 'Царёв', 'utug': 'Утюг'}
VOWELS = {'rest': 'Покой', 'a': '«А»', 'u': '«У»', 'i': '«И»'}
EYE, TARGET, LENS = (.462, .001, 1.594), (.16, .001, 1.593), 100
WIDTH, HEIGHT = 360, 192


def studio(args):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.cycles.samples = args.samples
    scene.cycles.seed = 160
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
    aim(scene.camera, EYE, TARGET)
    scene.camera.data.lens = LENS
    return scene


def sheet(out):
    cmd = ['ffmpeg', '-y', '-v', 'error']
    labels = []
    rows = []
    for role, name in ROLES.items():
        for stage, text in (('before', 'До'), ('after', 'После')):
            i = len(rows)
            for key in VOWELS:
                cmd += ['-i', str(out/f'{role}-{stage}-{key}.png')]
            rows.append(''.join(f'[{len(VOWELS)*i+n}:v]' for n in range(len(VOWELS)))+f'hstack=inputs={len(VOWELS)}[r{i}]')
            labels.append((name, text))
    graph = ';'.join(rows)+';[r0][r1][r2][r3]vstack=inputs=4,pad=iw+152:ih+120:132:76:0x10171f'
    def label(text, x, y, size=21, color='white'):
        return f",drawtext=font=DejaVu Sans:fontsize={size}:fontcolor={color}:x={x}:y={y}:text='{text}'"
    graph += label('Два ключа    /    Артикуляция', 20, 12, 25)
    graph += label('Один ракурс    /    100 мм', 'w-tw-20', 16, 18, '0xB7C7D4')
    for i, vowel in enumerate(VOWELS.values()):
        graph += label(vowel, f'{132+WIDTH*i}+({WIDTH}-tw)/2', 46)
    for i, (name, text) in enumerate(labels):
        y = 76+HEIGHT*i+HEIGHT//2
        graph += label(name, 20, y-25)+label(text, 20, y+7, 19, '0x89E5CC' if i%2 else '0xB7C7D4')
    graph += label('Blender Cycles    /    Сетки P35H и позы C++    /    Один свет    /    Вне UE',
                   20, 'h-30', 18, '0xB7C7D4')
    subprocess.run(cmd+['-filter_complex', graph, '-frames:v', '1', '-q:v', '3',
                        str(out/'Speech.jpg')], check=True)


def render(args):
    out = args.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    builds = {'before': args.before.resolve()}
    if args.after:
        builds['after'] = args.after.resolve()
    scene = studio(args)
    keep = set(scene.objects)
    report = dict(blender=bpy.app.version_string, eye=EYE, target=TARGET, lens=LENS, studio=STUDIO,
                  width=WIDTH, height=HEIGHT, samples=args.samples, seed=scene.cycles.seed,
                  builds={k: digest(v) for k, v in builds.items()}, actors={})
    with TemporaryDirectory(dir=out) as job:
        pose = Path(job)/'face.bin'
        for role, data in [('hero', args.data), ('utug', args.utug)]:
            source = Source(data.resolve(), role)
            rig = source/'runtime/hero.rig'
            stats = dict(rig=digest(rig), maps={p.name: digest(p) for p in (source/'hero').glob('*.png')},
                         poses={})
            report['actors'][role] = stats
            for stage, exe in builds.items():
                cells = {}
                stats['poses'][stage] = cells
                for key in VOWELS:
                    line = subprocess.check_output([exe, rig, role, key, pose], text=True)
                    who, vowel, jaw, rounded, face_mm, teeth_mm = line.strip().split(',')
                    if (who, vowel) != (role, key):
                        raise ValueError('Unexpected actor or pose')
                    cue = (float(jaw), float(rounded))
                    if stage == 'after' and stats['poses']['before'][key]['cue'] != cue:
                        raise ValueError('Speech controls differ between builds')
                    hero_preview.place(source, pose, Vector(), Matrix.Identity(3), (0, 0, 0, 0), obj)
                    dest = out/f'{role}-{stage}-{key}.png'
                    scene.render.filepath = str(dest)
                    bpy.ops.render.render(write_still=True)
                    cells[key] = dict(cue=cue, face_max_mm=float(face_mm), teeth_max_mm=float(teeth_mm),
                                      pose=digest(pose), frame=digest(dest))
                    for item in set(scene.objects)-keep:
                        bpy.data.objects.remove(item, do_unlink=True)
                    bpy.data.orphans_purge(do_recursive=True)
                if len({row['pose'] for row in cells.values()}) != len(VOWELS):
                    raise ValueError('Identical vowel poses')
    (out/'speech.json').write_text(json.dumps(report, indent=2)+'\n')
    if args.after:
        sheet(out)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('data', 'utug', 'before', 'out'):
        cli.add_argument(key, type=Path)
    cli.add_argument('--after', type=Path)
    cli.add_argument('--samples', type=int, default=16)
    cli.add_argument('--threads', type=int, default=4)
    render(cli.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else None))
