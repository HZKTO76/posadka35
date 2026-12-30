"""Из unreal/. Сравнение камер на 30/60/120 Гц и малый клип предметных планов.
CSV из Tests/RiverMode.inl, звук из микшера C++, кадры из RiverView.py.
"""
import argparse
import csv
from pathlib import Path
import subprocess

from CafeClip import stamp
from FirstClip import HEADER


def check(out):
    with (out/'river-frames.csv').open() as source:
        rows = list(csv.DictReader(source))
    sample = []
    for page, events in [(16, ['locker', 'keys', 'warning', 'tap', 'tap']), (17, ['ambush'])]:
        common = {}
        by_time = None
        for hz in (30, 60, 120):
            take = [r for r in rows if int(r['page']) == page and int(r['hz']) == hz]
            assert len(take) == hz*(19 if page == 16 else 15)//4
            assert [r['effect'] for r in take if r['effect']] == events
            signal = [(i/hz, r['effect']) for i, r in enumerate(take) if r['effect']]
            if by_time is None:
                by_time = signal
            assert signal == by_time
            for i, r in enumerate(take):
                assert int(r['frame']) == i
                if i % (hz//30) or i*30//hz >= 30*(19 if page == 16 else 15)//4:
                    continue
                index = i*30//hz
                pose = [float(r[k]) for k in list(r)[3:-1]]
                if hz == 30:
                    common[index] = pose
                else:
                    assert max(abs(a-b) for a, b in zip(pose, common[index])) < .002
            if hz == 60:
                sample.extend(take)
    print(f'River shots OK, {len(rows)} frames at 30/60/120 Hz, cues aligned')
    return sample


def cut(out, film, rows):
    import numpy as np
    assert len(rows) == 510
    for i in range(102):
        if not (film/f'{i:04}.jpg').is_file():
            raise ValueError(f'Missing frame {i}')
    samples = np.zeros((len(rows)*800, 2), dtype=np.int32)
    for i, row in enumerate(rows):
        if row['effect']:
            raw = subprocess.check_output([out/'sound/RiverSound', row['effect']])
            stereo = np.frombuffer(raw, dtype='<i2').reshape(-1, 2)
            samples[i*800:i*800+len(stereo)] += stereo
    assert np.abs(samples).max() < 32767
    words = HEADER
    lines = [(0, 850, 'Tag', 930, 35, 'ПОСАДКА 35    /    Blender Cycles   ·   Вне UE'),
             (0, 475, 'Cue', 26, 35, '16    /    ОБЫЧНАЯ СУМКА'),
             (475, 850, 'Cue', 26, 35, '17    /    СХОД С МАРШРУТА'),
             (0, 100, 'Line', 480, 505, 'Царёв     Тридцать пятая. Ключ подошёл.'),
             (100, 180, 'Line', 480, 505, 'За колонной     До отбоя. Только вдвоём.'),
             (180, 300, 'Line', 480, 505, 'Утюг     Царь, за колонной! Витя! Голос с дорожки!'),
             (300, 330, 'Cue', 380, 35, 'E    •'),
             (330, 410, 'Cue', 380, 35, 'E    •  •'),
             (330, 475, 'Line', 480, 505, 'Утюг     Два коротких. Понял, брат. Встречаемся у трапа.'),
             (475, 575, 'Line', 480, 505, 'Сорвалось крепление. Жди сигнала.'),
             (575, 665, 'Line', 480, 505, 'E    Подхватить трап'),
             (665, 712, 'Line', 480, 505, 'Держим вдвоём.'),
             (712, 850, 'Line', 480, 505, 'Царёв     Брат, в глазах поплыло. Забери ключи.')]
    for a, b, style, x, y, label in lines:
        words += f'Dialogue: 0,{stamp(a)},{stamp(b)},{style},,0,0,0,,'
        words += r'{\pos('+f'{x},{y}'+')}'+label+'\n'
    (out/'river.ass').write_text(words, encoding='utf8')
    subprocess.run(['ffmpeg', '-v', 'error', '-y', '-framerate', '12', '-i', str(film/'%04d.jpg'),
                    '-f', 's16le', '-ar', '48000', '-ac', '2', '-i', 'pipe:0',
                    '-vf', 'setsar=1,pad=576:324:0:42:0x0c1219,ass=river.ass',
                    '-c:v', 'libx264', '-crf', '23', '-threads', '2', '-pix_fmt', 'yuv420p',
                    '-c:a', 'aac', '-b:a', '56k', '-movflags', '+faststart', '-t', '8.5', 'River.mp4'],
                   input=samples.astype('<i2').tobytes(), cwd=out, check=True)
    subprocess.run(['ffmpeg', '-v', 'error', '-xerror', '-i', 'River.mp4', '-f', 'null', '-'],
                   cwd=out, check=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('out', type=Path)
    parser.add_argument('--check', action='store_true')
    parser.add_argument('--film', type=Path)
    args = parser.parse_args()
    result = check(args.out)
    if not args.check:
        cut(args.out.resolve(), (args.film or args.out/'film').resolve(), result)
