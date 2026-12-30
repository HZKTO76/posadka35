"""Burn C++ captions onto the 10-second cafe preview at 12 fps.
Requires the successful prologue take, option 1. Sound is raw CafeFoley PCM.
"""
from pathlib import Path
import subprocess
import sys
from FirstClip import HEADER


def stamp(cs):
    return f'0:00:{cs//100:02}.{cs%100:02}'


def main(folder, sound):
    folder, sound = Path(folder).resolve(), Path(sound).resolve()
    for frame in range(120):
        if not (folder/f'{frame:04}.png').is_file():
            raise ValueError(f'Missing frame {frame}')
    if sound.stat().st_size != 10*48000*4:
        raise ValueError('Expected 10 s of PCM stereo')
    words = [s.split('\t', 1)[1] for s in (folder/'cafe.tsv').read_text(encoding='utf-8').splitlines()]
    assert len(words) == 1000 and 'Друг зайдёт' in words[100] and 'Ключ забрал' in words[830]
    events = [(0, 1000, 'Tag', '932,34', 'ПОСАДКА 35    /    Blender Cycles    ·    Вне UE'),
              (0, 240, 'Cue', '28,34', 'ПРОЛОГ     /     ДВА КОРОТКИХ'),
              (240, 281, 'Cue', '28,34', 'E     Передать ключ для Царёва'),
              (281, 420, 'Cue', '28,34', 'Успел'),
              (635, 1000, 'Cue', '28,34', 'ПОСЛЕ НАЛЁТА')]
    first = 0
    for i in range(1, len(words)+1):
        if i < len(words) and words[i] == words[first]:
            continue
        line = words[first]
        if line:
            if '    ' in line:
                who, line = line.split('    ', 1)
                line = r'{\b1\c&HB0E4FF&}'+who+r'{\rLine}     '+line
            events.append((first, i, 'Line', '480,505', line))
        first = i
    script = HEADER
    for a, b, style, xy, line in events:
        script += f'Dialogue: 0,{stamp(a)},{stamp(b)},{style},,0,0,0,,'
        script += r'{\pos('+xy+')}'+line+'\n'
    (folder/'lines.ass').write_text(script, encoding='utf-8')
    subprocess.run(['ffmpeg', '-v', 'error', '-y', '-framerate', '12', '-i', '%04d.png',
                    '-f', 's16le', '-ar', '48000', '-ac', '2', '-i', str(sound),
                    '-vf', 'setsar=1,pad=640:360:0:46:0x0c1219,ass=lines.ass',
                    '-c:v', 'libx264', '-threads', '2', '-crf', '23', '-pix_fmt', 'yuv420p',
                    '-af', 'volume=6dB', '-c:a', 'aac', '-b:a', '72k', '-movflags', '+faststart',
                    '-t', '10', 'TwoKnocks.mp4'], cwd=folder, check=True)


if __name__ == '__main__':
    main(*sys.argv[1:])
