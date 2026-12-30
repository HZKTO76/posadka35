"""Verification take 0 1 1. Render GateView at 640 px, 12 fps first.
python3 -B Tests/GateClip.py FRAMES REVIEW_OUTPUT
Uses C++ lines.tsv and reply.raw, ffmpeg, libass, DejaVu Sans. No actor recordings.
"""
import csv
from pathlib import Path
import subprocess
import sys

from CafeClip import stamp
from FirstClip import HEADER


def main(frames, review):
    out, src = Path(frames).resolve(), Path(review).resolve()
    sound = src/'reply.raw'
    with (out/'timeline.csv').open() as f:
        grid = list(csv.DictReader(f))
    if len(grid) != 120 or sound.stat().st_size != 10*48000*4:
        raise ValueError('Expected 10 seconds at 12 fps and 48 kHz stereo PCM16')
    if sorted({int(row['cut']) for row in grid}) != list(range(6)):
        raise ValueError('Missing camera angle')
    for i, row in enumerate(grid):
        if abs(float(row['t'])-(i+.5)/12) > 1e-5 or not (out/f'{i:04d}.png').is_file():
            raise ValueError(f'Invalid frame {i}')
    with (src/'lines.tsv').open(encoding='utf8') as f:
        line = list(csv.reader(f, delimiter='\t'))[3]
    events = [(0, 1000, 'Cue', '28,34', '08   /   СТОЛЬКО ЗИМ'),
              (0, 1000, 'Tag', '932,34', 'ПОСАДКА 35    /    Blender Cycles   ·   Вне UE'),
              (210, 300, 'Cue', '415,34', 'Слушай стук'),
              (300, 325, 'Cue', '415,34', 'E    Ответить'),
              (325, 412, 'Cue', '415,34', 'В такт')]
    for index, (start, end, speaker) in enumerate(((30, 210, 'Утюг'), (415, 670, 'Царёв'),
                                                  (685, 983, 'Утюг')), 1):
        words = r'{\b1\c&HB0E4FF&}'+speaker+r'{\rLine}     '+line[index]
        events.append((start, end, 'Line', '480,505', words))
    script = HEADER
    for a, b, style, xy, caption in events:
        script += f'Dialogue: 0,{stamp(a)},{stamp(b)},{style},,0,0,0,,'
        script += r'{\pos('+xy+')}'+caption+'\n'
    (out/'gate.ass').write_text(script, encoding='utf-8')
    subprocess.run(['ffmpeg', '-y', '-v', 'error', '-framerate', '12', '-i', '%04d.png',
                    '-f', 's16le', '-ar', '48000', '-ac', '2', '-i', str(sound),
                    '-vf', 'setsar=1,pad=640:360:0:46:0x0c1219,ass=gate.ass',
                    '-c:v', 'libx264', '-crf', '24', '-threads', '2', '-pix_fmt', 'yuv420p',
                    '-af', 'volume=5dB', '-c:a', 'aac', '-b:a', '72k', '-movflags', '+faststart',
                    '-t', '10', 'Gate.mp4'], cwd=out, check=True)
    subprocess.run(['ffmpeg', '-v', 'error', '-xerror', '-i', 'Gate.mp4', '-f', 'null', '-'],
                   cwd=out, check=True)


if __name__ == '__main__':
    main(*sys.argv[1:])
