"""«Голос за стеклом», 8 s. Run after VerseView render --width 640 --fps 12 --camera inside.
python3 -B Tests/VerseClip.py VIDEO_DIR FREIGHT_DIR/truth.raw
The PCM includes the supplied r02 master, the square and the protagonist's two knocks.
"""
import csv
from itertools import groupby
from pathlib import Path
import subprocess
import sys

from CafeClip import stamp
from FirstClip import HEADER


def main(path, pcm):
    folder, sound = Path(path).resolve(), Path(pcm).resolve()
    with (folder/'movie.csv').open(encoding='utf-8') as stream:
        frames = list(csv.DictReader(stream))
    if len(frames) != 96 or sound.stat().st_size != 8*48000*4:
        raise ValueError('Expected 8 s at 12 fps with stereo PCM16 at 48 kHz')
    for i, frame in enumerate(frames):
        if (not (folder/f'frame-{i:04d}.png').is_file() or abs(float(frame['t'])-i/12) > .0001
                or frame['camera'] != 'inside'):
            raise ValueError(f'Expected interior shot at frame {i}')
    events = [(0, 800, 'Tag', '932,34', 'ПОСАДКА 35    /    Blender Cycles    ·    Вне UE'),
              (0, 210, 'Cue', '28,34', '04    /    ГОЛОС ЗА СТЕКЛОМ'),
              (210, 290, 'Cue', '28,34', 'E     Вступить'),
              (290, 540, 'Cue', '28,34', 'УТЮГУ    /    Первая строка'),
              (540, 620, 'Cue', '28,34', 'E     Закончить строку'),
              (620, 800, 'Cue', '28,34', 'УТЮГУ    /    Вторая строка')]
    first = 0
    for line, group in groupby(frames, key=lambda row: row['line']):
        end = first+len(list(group))
        if line:
            caption = r'{\b1\c&HB0E4FF&}Царёв{\rLine}     '+line
            events.append((round(first*100/12), round(end*100/12), 'Line', '480,505', caption))
        first = end
    if len(events) != 9 or 'Дюши' not in events[-2][-1]:
        raise ValueError('Expected the complete truthful take')
    script = HEADER
    for a, b, style, xy, line in events:
        script += f'Dialogue: 0,{stamp(a)},{stamp(b)},{style},,0,0,0,,'
        script += r'{\pos('+xy+')}'+line+'\n'
    (folder/'lines.ass').write_text(script, encoding='utf-8')
    subprocess.run(['ffmpeg', '-v', 'error', '-y', '-framerate', '12', '-i', 'frame-%04d.png',
                    '-f', 's16le', '-ar', '48000', '-ac', '2', '-i', str(sound),
                    '-vf', 'setsar=1,pad=640:360:0:46:0x0c1219,ass=lines.ass',
                    '-c:v', 'libx264', '-threads', '2', '-crf', '23', '-pix_fmt', 'yuv420p',
                    '-af', 'volume=4dB', '-c:a', 'aac', '-b:a', '72k', '-movflags', '+faststart',
                    '-t', '8', 'Voice.mp4'], cwd=folder, check=True)
    subprocess.run(['ffmpeg', '-xerror', '-v', 'error', '-i', 'Voice.mp4', '-f', 'null', '-'],
                   cwd=folder, check=True)


if __name__ == '__main__':
    main(*sys.argv[1:])
