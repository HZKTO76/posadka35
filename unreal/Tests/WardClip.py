"""№21. 84 внешних кадра WardPair --sequence и успешная ветка PCM из игры.
Из unreal/ — python3 -B Tests/WardClip.py Saved/Ward/ward
"""
from pathlib import Path
import subprocess
import sys

from CafeClip import stamp
from FirstClip import HEADER


def main(folder):
    out = Path(folder).resolve()
    if not all((out/'frames'/f'{i:04d}.jpg').is_file() for i in range(84)):
        raise ValueError('Expected 84 frames from WardPair --sequence')
    sound = subprocess.check_output([out/'WardSound', 'caught21'])
    if len(sound) != 7*48000*2*2:
        raise ValueError('Expected stereo PCM16 at 48 kHz')
    events = [
        (0, 700, 'Cue', '26,35', '21   /   ПАЛАТА С ВИДОМ'),
        (0, 700, 'Tag', '934,35', 'ПОСАДКА 35    /    Blender Cycles   ·   Вне UE'),
        (143, 186, 'Cue', '386,35', 'Е   Ответить'),
        (190, 320, 'Line', '480,505', r'{\b1\c&HB0E4FF&}Царёв{\rLine}     Ты вторую строчку забыл.'),
        (345, 440, 'Cue', '386,35', 'Е   Лови раму'),
        (440, 480, 'Cue', '386,35', 'Удерживай'),
        (480, 564, 'Cue', '386,35', 'Поймал'),
        (580, 696, 'Line', '480,505', r'{\b1\c&HB0E4FF&}Утюг{\rLine}     Ты сам её допоёшь.'),
    ]
    script = HEADER
    for a, b, style, xy, caption in events:
        script += f'Dialogue: 0,{stamp(a)},{stamp(b)},{style},,0,0,0,,'
        script += r'{\pos('+xy+')}'+caption+'\n'
    (out/'ward.ass').write_text(script, encoding='utf-8')
    subprocess.run(['ffmpeg', '-v', 'error', '-y', '-framerate', '12', '-i', 'frames/%04d.jpg',
                    '-f', 's16le', '-ar', '48000', '-ac', '2', '-i', 'pipe:0',
                    '-vf', 'setsar=1,pad=576:324:0:42:0x0c1219,ass=ward.ass',
                    '-c:v', 'libx264', '-crf', '23', '-threads', '2', '-pix_fmt', 'yuv420p',
                    '-c:a', 'aac', '-b:a', '48k', '-movflags', '+faststart',
                    '-t', '7', 'Ward.mp4'], input=sound, cwd=out, check=True)
    subprocess.run(['ffmpeg', '-v', 'error', '-xerror', '-i', 'Ward.mp4', '-f', 'null', '-'],
                   cwd=out, check=True)


if __name__ == '__main__':
    main(*sys.argv[1:])
