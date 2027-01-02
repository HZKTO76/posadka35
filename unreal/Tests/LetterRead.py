"""Фрагмент №42, 24 кадра/с по тактам LetterExport. Для запуска вне UE см. LetterTrip.md."""
import argparse
import csv
from pathlib import Path
import subprocess
import sys
import tempfile
from types import SimpleNamespace


def conversation(folder):
    audio = folder / 'read.s16'
    if audio.stat().st_size != 8 * 48000 * 4:
        raise ValueError('Expected 8 s of stereo PCM exported by DuetVoice')
    with (folder / 'letter-cuts.csv').open(encoding='utf-8', newline='') as source:
        rows = [r for r in csv.DictReader(source) if r['phase'] == '8']
    if len(rows) != 960 or any(int(r['tick']) != 2041+i or r['choice'] != '3' for i, r in enumerate(rows)):
        raise ValueError('Expected LetterExport plan 4, shared reading')
    return audio, rows


def encode(folder, audio, rows, scratch):
    # Титры используют тот же кадр смены реплики, что и сигнал в стереобуфере.
    vf = ['format=yuv420p', 'gblur=sigma=0.78', 'unsharp=5:5:0.3:3:3:0', 'hqdn3d=6:4:4:3',
          'pad=480:268:0:0:color=0x0c1119']
    for i, row in enumerate(rows[::240]):
        text = scratch / f'{i}.txt'
        text.write_text(row['line'], encoding='utf-8')
        cond = f"enable='between(n,{i*48},{i*48+47})'"
        name = row['speaker']
        vf += [f"drawtext=font='DejaVu Sans Bold':text='{name}':x=12:y=208:fontsize=11:fontcolor=0x8ce6cb:{cond}",
               f"drawtext=font='DejaVu Sans':textfile={text.name}:x=12:y=227:fontsize=16:fontcolor=white:{cond}"]
    vf.append("drawtext=font='DejaVu Sans':text='Посадка 35    /    №42     •     Blender Cycles    /    вне UE'"
              ":x=12:y=250:fontsize=10:fontcolor=0x9faebe")
    return subprocess.Popen([
        'ffmpeg', '-v', 'error', '-y', '-nostdin', '-f', 'image2pipe', '-vcodec', 'mjpeg',
        '-framerate', '24', '-i', 'pipe:0', '-f', 's16le', '-ar', '48000', '-ac', '2', '-i', str(audio),
        '-vf', ','.join(vf), '-c:v', 'libx264', '-crf', '22', '-maxrate', '352k', '-bufsize', '550k',
        '-force_key_frames', '2,6', '-threads', '2', '-preset', 'fast', '-c:a', 'aac', '-b:a', '96k',
        '-movflags', '+faststart', 'read.mp4'], cwd=scratch, stdin=subprocess.PIPE)


def main(argv):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('data', type=Path)
    parser.add_argument('out', type=Path)
    parser.add_argument('utug', type=Path)
    parser.add_argument('--samples', type=int, default=10)
    args = parser.parse_args(argv)
    folder = args.out.resolve()
    audio, rows = conversation(folder)
    tests = Path(__file__).resolve().parent
    sys.path[:0] = [str(tests), str(tests.parent / 'Content/Python'), str(tests.parents[1] / 'tools/unreal')]
    import StarletView
    # Доступно и в Linux-сборках Blender без OpenImageDenoise.
    view = SimpleNamespace(out=folder, letter=4, data=args.data.resolve(), utug=args.utug.resolve(),
                           cast=None, partner=False, slip=False, home=None, dawn=False, steps=False,
                           delights=False, width=480, samples=args.samples, threads=6, no_denoise=True)
    with tempfile.TemporaryDirectory(dir=folder) as temp:
        scratch = Path(temp)
        frame = scratch / 'frame.jpg'
        cache = {}
        process = encode(folder, audio, rows, scratch)
        try:
            for row in rows[::5]:
                StarletView.frame(view, int(row['tick'])/120., frame, cache)
                process.stdin.write(frame.read_bytes())
        finally:
            process.stdin.close()
            process.wait()
        if process.returncode:
            raise RuntimeError('FFmpeg failed')
        (scratch / 'read.mp4').replace(folder / 'Letter.mp4')


if __name__ == '__main__':
    main(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else sys.argv[1:])
