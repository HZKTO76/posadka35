"""Собрать малый ролик из 144 кадров RowView --sequence и PCM RowSound.
Запуск из unreal/ — python3 -B Tests/RowClip.py Saved/Row/frames Saved/Row
"""
from pathlib import Path
import subprocess
import sys
from CafeClip import stamp
from FirstClip import HEADER


def main(folder, review):
    frames, out = Path(folder).resolve(), Path(review).resolve()
    for i in range(144):
        if not (frames/f'{i:04d}.jpg').is_file():
            raise ValueError(f'Missing frame {i}')
    lines = subprocess.check_output([out/'RowFrame', '--lines'], encoding='utf8').splitlines()
    if len(lines) != 3:
        raise ValueError('Expected three lines from the duet')
    sound = subprocess.check_output([out/'sound/RowSound', 'Content/PosadkaStory/Music/r02.mp3', 'mix13'])
    if len(sound) != 12*2*2*48000:
        raise ValueError('Expected 12 s PCM16 stereo')
    cues = [(0, 1200, 'Cue', '26,35', '13    /    ПЕРВЫЙ РЯД'),
            (0, 1200, 'Tag', '934,35', 'ПОСАДКА 35    /    Blender Cycles   ·   Вне UE'),
            (590, 633, 'Cue', '262,35', 'E   Передать микрофон'),
            (633, 710, 'Cue', '262,35', 'В такт')]
    for i, (start, end, speaker) in enumerate(((40, 386, 'Царёв'), (410, 581, 'Царёв'),
                                               (740, 1081, 'Утюг'))):
        words = r'{\b1\c&HB0E4FF&}'+speaker+r'{\rLine}     '+lines[i]
        cues.append((start, end, 'Line', '480,505', words))
    script = HEADER
    for a, b, style, xy, caption in cues:
        script += f'Dialogue: 0,{stamp(a)},{stamp(b)},{style},,0,0,0,,'
        script += r'{\pos('+xy+')}'+caption+'\n'
    (out/'row.ass').write_text(script, encoding='utf8')
    subprocess.run(['ffmpeg', '-v', 'error', '-y', '-framerate', '12', '-i', str(frames/'%04d.jpg'),
                    '-f', 's16le', '-ar', '48000', '-ac', '2', '-i', 'pipe:0',
                    '-vf', 'setsar=1,pad=576:324:0:42:0x0c1219,ass=row.ass',
                    '-c:v', 'libx264', '-crf', '23', '-threads', '2', '-pix_fmt', 'yuv420p',
                    '-c:a', 'aac', '-b:a', '64k', '-movflags', '+faststart',
                    '-t', '12', 'Front.mp4'], input=sound, cwd=out, check=True)
    subprocess.run(['ffmpeg', '-v', 'error', '-xerror', '-i', 'Front.mp4', '-f', 'null', '-'],
                   cwd=out, check=True)


if __name__ == '__main__':
    main(*sys.argv[1:])
