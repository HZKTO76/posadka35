"""№22. Склейка погрузки и реплики после поездки. Без актёрских голосов."""
from pathlib import Path
import subprocess
import sys

from CafeClip import stamp
from FirstClip import HEADER


def main(folder):
    out = Path(folder).resolve()
    if not all((out/'frames'/f'{i:04d}.jpg').is_file() for i in range(162)):
        raise ValueError('Expected 162 frames from WestView --sequence')
    sound = subprocess.check_output([out/'WestSound', 'scene22'])
    if len(sound) != 13500*48*4:
        raise ValueError('Expected stereo PCM16 at 48 kHz')
    events = [
        (0, 1350, 'Cue', '26,35', '22    /    НА ЗАПАД'),
        (0, 1350, 'Tag', '934,35', 'ПОСАДКА 35    /    Blender Cycles   ·   Вне UE'),
        (0, 110, 'Tag', '935,504', 'ЦРБ     /     ПРИЁМНОЕ ОТДЕЛЕНИЕ'),
        (110, 153, 'Line', '480,505', 'E     Закрепить сумку'),
        (153, 450, 'Line', '480,505', 'Сумка закреплена. Диктофон цел.'),
        (550, 700, 'Line', '480,505', 'За рулём Утюг'),
        (700, 950, 'Cue', '317,35', 'Через 1,78 км'),
        (700, 940, 'Line', '480,505', r'{\b1\c&HB0E4FF&}Царёв{\rLine}     Брось меня у съезда. За тобой не поедут.'),
        (950, 1145, 'Cue', '317,35', '3   /   Начать припев'),
        (950, 1145, 'Line', '480,505', r'{\b1\c&HB0E4FF&}Утюг{\rLine}     Пускай первый сгорит…'),
        (1162, 1350, 'Line', '480,505', r'{\b1\c&HB0E4FF&}Царёв{\rLine}     Второй ключ у меня.'),
    ]
    script = HEADER
    for a, b, style, xy, caption in events:
        script += f'Dialogue: 0,{stamp(a)},{stamp(b)},{style},,0,0,0,,'
        script += r'{\pos('+xy+')}'+caption+'\n'
    (out/'west.ass').write_text(script, encoding='utf-8')
    subprocess.run(['ffmpeg', '-v', 'error', '-y', '-framerate', '12', '-i', 'frames/%04d.jpg',
                    '-f', 's16le', '-ar', '48000', '-ac', '2', '-i', 'pipe:0',
                    '-vf', 'setsar=1,pad=576:324:0:42:0x0c1219,ass=west.ass',
                    '-c:v', 'libx264', '-crf', '27', '-preset', 'slow', '-threads', '2', '-pix_fmt', 'yuv420p',
                    '-c:a', 'aac', '-b:a', '48k', '-movflags', '+faststart',
                    '-t', '13.5', 'West.mp4'], input=sound, cwd=out, check=True)
    subprocess.run(['ffmpeg', '-v', 'error', '-xerror', '-i', 'West.mp4', '-f', 'null', '-'],
                   cwd=out, check=True)


if __name__ == '__main__':
    main(*sys.argv[1:])
