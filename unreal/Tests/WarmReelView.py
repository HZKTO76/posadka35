"""Кадры №37 из C++ в Blender 4.3. Утюг, Царёв и реквизит.
Из unreal/: PYTHONPATH=../tools/unreal:Content/Python python -B Tests/WarmReelView.py EXE DATA UTUG OUT
Для видео добавить --foley EXE_WARM_REEL_SOUND. Голосовых записей нет.
"""
import argparse
from pathlib import Path
import subprocess
import bpy
from HaltExitView import setup, pose, camera
from DeskStrikeView import stream


def render(args):
    base = [args.exe.resolve(), args.data, args.utug]
    outfit = (args.wardrobe or args.data, args.slot) if args.slot else None
    scene, props, lamps, actors = setup(args, base, outfit=outfit)
    clip = args.foley is not None
    scene.render.resolution_x, scene.render.resolution_y = 576, 242
    scene.render.threads_mode, scene.render.threads = 'FIXED', 3
    args.out.mkdir(exist_ok=True, parents=True)
    path = args.out.resolve()/'shot.png'
    scene.render.filepath = str(path)
    ff = ['ffmpeg', '-loglevel', 'error', '-y']
    if clip:
        # Реплики чата из Take::Line. Только оформление подложки внешнее.
        audio = args.out/'watch.s16'
        with audio.open('wb') as f:
            subprocess.run([args.foley.resolve(), 'Watch'], stdout=f, check=True)
        filters = ['pad=iw:ih+72:0:0:0x101c28']
        for text, y, times, colour in (
                ('БПАН    /    Почём ромашки?', 256, 'between(n,2,22)', '0xe9f3ff'),
                ('БПАН    /    Сообщение удалено', 256, 'between(n,23,43)', '0xb0beba'),
                ('№37    /    Утюг       ·       Blender 4.3 Cycles и звук C++ вне UE', 287, '1', '0x8dcfca')):
            filters.append(f"drawtext=font=DejaVu Sans:fontsize=16:x=16:y={y}:fontcolor={colour}:text='{text}':enable='{times}'")
        encode = subprocess.Popen(ff+['-f','image2pipe','-framerate','15','-vcodec','png','-i','pipe:0',
            '-f','s16le','-ar','48000','-ac','2','-i',audio,'-vf',','.join(filters),
            '-pix_fmt','yuv420p','-crf','25','-c:v','libx264','-threads','2','-c:a','aac','-b:a','56k',
            '-movflags','+faststart',args.out/'Watch.mp4'], stdin=subprocess.PIPE)
    command = [*base, '--watch' if clip else '--shots']
    if outfit:
        command.extend([outfit[0], str(outfit[1])])
    with stream(command) as src:
        for n in range(69 if clip else 11):
            tick, lens = pose(src, scene, props, lamps, actors)
            assert tick == (n*8 if clip else n)
            if args.collar:
                if n not in (6, 10):
                    continue
                scene.render.resolution_x, scene.render.resolution_y = 480, 300
                if n == 6:
                    camera(scene, (22, -29, 160), (82, -52, 147), 43)
                else:
                    camera(scene, (53, 16, 138), (-4, 0, 124), 43)
            elif args.portrait:
                if n != 10:
                    continue
                scene.render.resolution_x, scene.render.resolution_y = 448, 336
                camera(scene, (78, 26, 133), (-4, 1, 130), 43)
            elif args.seat:
                if n != 10:
                    continue
                camera(scene, lens[:3], lens[3:6], lens[6])
                bpy.ops.render.render(write_still=True)
                subprocess.run(ff+['-i',path,'-frames:v','1','-q:v','2',args.out/'driver.jpg'], check=True)
                scene.render.resolution_x, scene.render.resolution_y = 576, 384
                camera(scene, (20, 56, 130), (-14, 0, 108), 60)
            elif args.rim:
                if n != 10:
                    continue
                scene.render.resolution_x, scene.render.resolution_y = 448, 334
                camera(scene, (71, -24, 140), (38, -15, 116), 36)
            else:
                camera(scene, lens[:3], lens[3:6], lens[6])
            bpy.ops.render.render(write_still=True)
            if clip:
                encode.stdin.write(path.read_bytes())
            else:
                subprocess.run(ff+['-i',path,'-frames:v','1','-q:v','2',args.out/f'{n:02}.jpg'], check=True)
    path.unlink()
    if clip:
        encode.stdin.close()
        assert encode.wait() == 0
        audio.unlink()


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('exe','data','utug','out'):
        parser.add_argument(name,type=Path)
    parser.add_argument('--samples',type=int,default=5)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--foley', type=Path)
    mode.add_argument('--rim', action='store_true', help='План 137, контроль хвата на такте 339')
    parser.add_argument('--slot', type=int, choices=range(4), default=0)
    parser.add_argument('--wardrobe', type=Path, help='Каталог данных с P35W и атласами одежды Утюга')
    mode.add_argument('--collar', action='store_true', help='Ворот в звонке на такте 232 и в Читырке на такте 339')
    mode.add_argument('--portrait', action='store_true', help='Общий ракурс для сравнения комплектов')
    mode.add_argument('--seat', action='store_true', help='План 137 и посадка сбоку на такте 339')
    parser.set_defaults(cuts=True)
    render(parser.parse_args())
