"""Монтаж №23–24 из StarletView. Стерео шумов игры, без озвучки реплик."""
from pathlib import Path
import subprocess
import sys

from CafeClip import stamp
from FirstClip import HEADER


def main(folder):
    out = Path(folder).resolve()
    if not all((out/'frames'/f'{i:04d}.jpg').is_file() for i in range(228)):
        raise ValueError('Expected 228 frames from StarletView --sequence')
    # Кадры для 19 с на общей сетке 120 Гц из StarletCast.cpp.
    sound = bytearray(19 * 48000 * 4)
    stop = 0
    for tick, cue in [(100, 1), (258, 3), (400, 4), (694, 5),
                      (1100, 6), (1280, 7), (1500, 8), (1740, 10)]:
        clip = subprocess.check_output([out/'StarletSound', str(cue)])
        start = tick*400*4
        if start < stop or start+len(clip) > len(sound):
            raise ValueError('Unexpected cue duration')
        stop = start+len(clip)
        sound[start:stop] = clip
    events = [
        (0, 850, 'Cue', '26,35', '23    /    СТАРЛЕТ'),
        (850, 1900, 'Cue', '26,35', '24    /    БРОНЗА'),
        (0, 1900, 'Tag', '934,35', 'ПОСАДКА 35    /    Blender Cycles   ·   Вне UE'),
        (0, 215, 'Line', '480,505', 'Помочь вернуть свет над прачечной'),
        (215, 333, 'Line', '480,505', 'Ключ от седьмого номера'),
        (333, 578, 'Line', '480,505', r'{\b1\c&HB0E4FF&}Царёв{\rLine}     Второй ключ… Ты его не отдал?'),
        (578, 838, 'Line', '480,505', r'{\b1\c&HD1E882&}Утюг{\rLine}     Тут он. Спи, я первый дежурю.'),
        (850, 1040, 'Line', '480,505', 'В подкладке что-то тяжёлое'),
        (1066, 1240, 'Line', '480,505', '1     Бронзовая птица'),
        (1250, 1400, 'Line', '480,505', '2     Диск из подкладки'),
        (1450, 1665, 'Line', '480,505', r'{\b1\c&HD1E882&}Утюг{\rLine}     Слышишь? Под птицей наш номер.'),
        (1665, 1890, 'Line', '480,505', r'{\b1\c&HB0E4FF&}Царёв{\rLine}     Тридцать пять… У меня такой на ключах.'),
    ]
    script = HEADER
    for a, b, style, xy, caption in events:
        script += f'Dialogue: 0,{stamp(a)},{stamp(b)},{style},,0,0,0,,'
        script += r'{\pos('+xy+')}'+caption+'\n'
    (out/'starlet.ass').write_text(script, encoding='utf-8')
    subprocess.run(['ffmpeg', '-v', 'error', '-y', '-framerate', '12', '-i', 'frames/%04d.jpg',
                    '-f', 's16le', '-ar', '48000', '-ac', '2', '-i', 'pipe:0',
                    '-vf', 'setsar=1,pad=576:324:0:42:0x0c1219,ass=starlet.ass',
                    '-c:v', 'libx264', '-crf', '27', '-preset', 'slow', '-threads', '2', '-pix_fmt', 'yuv420p',
                    '-c:a', 'aac', '-b:a', '48k', '-movflags', '+faststart',
                    '-t', '19', 'Starlet.mp4'], input=sound, cwd=out, check=True)
    subprocess.run(['ffmpeg', '-v', 'error', '-xerror', '-i', 'Starlet.mp4', '-f', 'null', '-'],
                   cwd=out, check=True)


if __name__ == '__main__':
    main(*sys.argv[1:])
