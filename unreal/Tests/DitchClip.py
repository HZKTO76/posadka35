"""Studio review of the successful №5 take. Render DitchView --width 588 --fps 15 first.
python3 -B Tests/DitchClip.py FRAME_DIR DITCH_DIR/rescue.raw
Requires ffmpeg with libass, libx264, AAC and DejaVu Sans. No game capture.
"""
from pathlib import Path
import subprocess
import sys

from CafeClip import stamp
from FirstClip import HEADER


def main(folder, pcm):
    out, source = Path(folder).resolve(), Path(pcm).resolve()
    if source.stat().st_size != 4*48000*4:
        raise ValueError('Expected four seconds of stereo PCM16, 48 kHz')
    for i in range(60):
        if not (out/f'latch-{i:03d}.png').is_file():
            raise ValueError(f'Missing frame {i}')
    # Cue and lines from APosadkaHud::DitchDirection, release at 2.35 s.
    events = [
        (0, 400, 'Tag', '932,24', 'ПОСАДКА 35    /    Blender Cycles    ·    Вне UE'),
        (0, 100, 'Cue', '28,24', '05    /    МИНУС ОДИН'),
        (100, 180, 'Cue', '28,24', 'Держи E до щелчка'),
        (180, 235, 'Cue', '28,24', 'Отпусти E   ·   Сейчас!'),
        (235, 400, 'Cue', '28,24', 'Есть! Дверь подалась.'),
        (0, 255, 'Line', '480,516', r'{\b1\c&HB0E4FF&}Царёв{\rLine}     Слышишь? Отодвинься.'),
        (255, 400, 'Line', '480,516', r'{\b1\c&HB0E4FF&}Парень{\rLine}     Саня… Они убили Саню.'),
    ]
    script = HEADER
    for begin, end, style, xy, line in events:
        script += f'Dialogue: 0,{stamp(begin)},{stamp(end)},{style},,0,0,0,,'
        script += r'{\pos('+xy+')}'+line+'\n'
    (out/'latch.ass').write_text(script, encoding='utf-8')
    subprocess.run(['ffmpeg', '-v', 'error', '-y', '-framerate', '15', '-i', 'latch-%03d.png',
                    '-f', 's16le', '-ar', '48000', '-ac', '2', '-i', str(source),
                    '-vf', 'setsar=1,pad=588:426:0:38:0x0c1219,ass=latch.ass',
                    '-c:v', 'libx264', '-threads', '2', '-crf', '23', '-pix_fmt', 'yuv420p',
                    '-af', 'volume=4dB', '-c:a', 'aac', '-b:a', '72k', '-movflags', '+faststart',
                    '-t', '4', 'Latch.mp4'], cwd=out, check=True)
    subprocess.run(['ffmpeg', '-v', 'error', '-xerror', '-i', 'Latch.mp4', '-f', 'null', '-'],
                   cwd=out, check=True)


if __name__ == '__main__':
    main(*sys.argv[1:])
