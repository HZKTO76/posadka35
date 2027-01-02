"""Фаза Call, план 133. Из unreal/ с bpy 4.3 и FFmpeg, см. Docs/Handoff/KioskKeys.md."""
import argparse
from pathlib import Path
import subprocess
import bpy
from HaltExitView import setup, pose, camera
from DeskStrikeView import stream


def record(args):
    base = [args.exe.resolve(), args.data, args.utug]
    scene, props, lamps, actors = setup(args, base)
    scene.render.resolution_x, scene.render.resolution_y = 576, 242
    scene.render.threads_mode, scene.render.threads = 'FIXED', 3
    scene.render.image_settings.file_format = 'PNG'
    args.out.mkdir(exist_ok=True, parents=True)
    with stream([*base, '--keys']) as src:
        for n in range(23):
            tick, lens = pose(src, scene, props, lamps, actors)
            assert tick == 200+n*8
            if args.stills and n not in (0, 4, 7, 11, 15, 21):
                continue
            camera(scene, lens[:3], lens[3:6], lens[6])
            scene.render.filepath = str(args.out.resolve()/f'{n:02}.png')
            bpy.ops.render.render(write_still=True)
    if args.stills:
        return
    ff = ['ffmpeg', '-v', 'error', '-y']
    sound = subprocess.check_output([args.foley.resolve(), 'Call'])
    assert len(sound) == 3200*48*4
    filters = ("pad=iw:ih+38:0:0:0x101c28,drawtext=font=DejaVu Sans:fontsize=16:x=14:y=252:"
               "fontcolor=0xb6efdf:text='№37    /    Ключи     ·     Blender 4.3 и звук C++ вне UE'")
    subprocess.run(ff+['-framerate', '15', '-i', args.out/'%02d.png', '-f','s16le','-ar','48000',
        '-ac','2','-i','pipe:0','-vf',filters,'-pix_fmt','yuv420p','-crf','22','-c:v','libx264',
        '-threads','2','-c:a','aac','-b:a','64k','-movflags','+faststart',args.out/'Keys.mp4'],
        input=sound[80000*4:], check=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('exe','data','utug','out','foley'):
        parser.add_argument(name,type=Path)
    parser.add_argument('--samples',type=int,default=4)
    parser.add_argument('--stills',action='store_true')
    parser.set_defaults(cuts=True)
    record(parser.parse_args())
