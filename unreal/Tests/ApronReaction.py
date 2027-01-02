"""Assemble plan 1 from ApronExport, StarletView and ApronClip --reaction."""
from pathlib import Path
from array import array
import csv
import math
import subprocess
import sys

# Tick numbers use the original 120 Hz clock, including the gap between shots.
ticks = [*range(960, 1248, 8), *range(2592, 3456, 8)]


def assemble(folder, dest):
    dest.mkdir(parents=True, exist_ok=True)
    with (folder/'cue1.csv').open(encoding='utf-8') as f:
        source = list(csv.DictReader(f))
    frames = [source[t] for t in ticks]
    files = [folder/f't{t/120:.2f}.jpg' for t in ticks]
    assert len(frames) == 144 and all(int(r['tick']) == t for r, t in zip(frames, ticks))
    assert all(p.is_file() for p in files)
    captions = []
    for i, (first, last, cut) in enumerate(((0, 18, 619), (18, 36, 620),
                                            (36, 72, 626), (72, 108, 621), (108, 144, 627))):
        assert all(int(r['cut']) == cut for r in frames[first:last])
        row = frames[first]
        title = (row['speaker']+'. ' if row['speaker'] else '') + row['line']
        if not i:
            title = '[Музыка на перроне]'
        assert title
        captions.append(f"{i+1}\n00:00:0{first/15:.3f} --> 00:00:0{last/15:.3f}".replace('.', ',')+'\n'+title+'\n')
    (dest/'reaction.srt').write_text('\n'.join(captions), encoding='utf-8')
    with (dest/'frames.csv').open('w', encoding='utf-8', newline='') as f:
        writer = csv.DictWriter(f, fieldnames=list(frames[0]), lineterminator='\n')
        writer.writeheader()
        writer.writerows(frames)
    track = (folder/'reaction.s16').resolve()
    assert track.stat().st_size == len(frames)*48000*4//15
    video = ("nlmeans=s=5.5:p=5:r=9,hqdn3d=7:6:8:6,pad=480:270:0:22:color=0x0d141c,"
             "drawtext=font='DejaVu Sans':fontsize=11:fontcolor=0xabced6:x=12:y=5:"
             "text='ПОСАДКА 35    /    №73           BLENDER  •  ВНЕ UE    /    БЕЗ ОЗВУЧКИ',"
             "subtitles=reaction.srt:force_style='Fontname=DejaVu Sans,FontSize=15,"
             "BorderStyle=1,Outline=0,Shadow=0,MarginV=16',format=yuv420p")
    with subprocess.Popen([
            'ffmpeg', '-nostdin', '-loglevel', 'error', '-f', 'mjpeg', '-framerate', '15',
            '-i', 'pipe:0', '-f', 's16le', '-ar', '48000', '-ac', '2', '-i', track,
            '-vf', video, '-c:v', 'libx264', '-threads', '3', '-preset', 'medium', '-crf', '22',
            '-maxrate', '500k', '-bufsize', '500k', '-c:a', 'aac', '-b:a', '88k',
            '-movflags', '+faststart', '-metadata', 'title=Посадка 35 · №73 · Blender / вне UE',
            'reaction.mp4'], stdin=subprocess.PIPE, cwd=dest) as process:
        for p in files:
            process.stdin.write(p.read_bytes())
        process.stdin.close()
        if process.wait():
            raise SystemExit(process.returncode)

    # Decode the actual movie. A shifted or absent track fails even if the
    # container advertises 9.6 s of stereo. Each shot has its own reference.
    raw = track.read_bytes()
    decoded = subprocess.check_output([
        'ffmpeg', '-nostdin', '-v', 'error', '-xerror', '-i', dest/'reaction.mp4',
        '-map', '0:a:0', '-f', 's16le', '-', '-map', '0:v:0', '-f', 'null', '-'])
    assert len(decoded) == len(raw)
    with (dest/'sound.csv').open('w', encoding='utf-8', newline='') as f:
        writer = csv.writer(f, lineterminator='\n')
        writer.writerow(('start_ms', 'end_ms', 'raw_peak', 'aac_peak', 'correlation'))
        bounds = (0, 1200, 2400, 4800, 7200, 9600)
        for start, end in zip(bounds, bounds[1:]):
            a, b = [array('h', data[start*192:end*192]) for data in (raw, decoded)]
            if sys.byteorder != 'little':
                a.byteswap()
                b.byteswap()
            corr = sum(x*y for x, y in zip(a, b)) / math.sqrt(sum(x*x for x in a)*sum(y*y for y in b))
            assert corr > .70 and max(map(abs, b)) < 32767
            writer.writerow((start, end, max(map(abs, a)), max(map(abs, b)), f'{corr:.4f}'))


if __name__ == '__main__':
    if sys.argv[1:] == ['--times']:
        print(' '.join(f'{t/120:.5f}' for t in ticks))
    elif len(sys.argv) == 3:
        assemble(Path(sys.argv[1]), Path(sys.argv[2]))
    else:
        raise SystemExit('Use --times or give the export directory and a fresh output directory.')
