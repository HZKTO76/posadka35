"""Burn the C++ take's timing, lines and cues onto Cycles verification footage.
Run after FirstView.py --width 640 --scope --samples 3 (see FirstReview.sh).
Requires ffmpeg with libass, libx264, AAC and DejaVu Sans. No game footage.
"""
import argparse
import csv
from pathlib import Path
import subprocess

HEADER = """[Script Info]
ScriptType: v4.00+
PlayResX: 960
PlayResY: 540
ScaledBorderAndShadow: yes
[V4+ Styles]
Format: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, BorderStyle, Outline, Shadow, Alignment, MarginL, MarginR, MarginV, Encoding
Style: Cue,DejaVu Sans,21,&H00B7E1FF,&H00FFFFFF,&H00000000,&H00000000,1,0,0,0,100,100,0,0,1,0,0,4,28,28,0,1
Style: Tag,DejaVu Sans,18,&H00D4CEC4,&H00FFFFFF,&H00000000,&H00000000,0,0,0,0,100,100,0,0,1,0,0,6,28,28,0,1
Style: Line,DejaVu Sans,24,&H00F6F7FB,&H00FFFFFF,&H00000000,&H00000000,0,0,0,0,100,100,0,0,1,0,0,5,18,18,0,1
[Events]
Format: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text
"""


def stamp(index):
    t = round(index*100/12)
    return f'0:00:{t//100:02d}.{t%100:02d}'


def main(args):
    work = args.folder.resolve()
    with (work/'shots.csv').open() as f:
        keys = [r['name'] for r in csv.DictReader(f)]
    lines = args.captions.read_text(encoding='utf-8').splitlines()
    if len(lines) not in (144, 156) or args.start < 0 or not keys or len(keys)+args.start != len(lines):
        raise ValueError('Expected a continuous take ending at 12 or 13 seconds at 12 fps')
    script = HEADER
    sequence = []
    for i, line in enumerate(lines[args.start:]):
        when, name, words, prompt = line.split('\t')
        key = keys[i]
        if abs(float(key)-float(when)) > .000002 or abs(float(when)-(i+args.start+.5)/12) > .000002:
            raise ValueError(f'Clock mismatch at {i}')
        image = work/(key+'.png')
        if not image.is_file() or key != f'{(i+args.start+.5)/12:09.6f}':
            raise ValueError(f'Missing expected frame {i}')
        sequence.append(f"file '{key}.png'\n")
        shade = '&HB0E4FF&' if name == 'Царёв' else '&HD1E882&'
        speaker = r'{\b1\c'+shade+'}'+name+r'{\rLine}'
        for style, coord, body in (
                ('Cue', '28,34', prompt), ('Tag', '932,34', 'ПЕРВЫЙ РЯД    /    Blender Cycles    ·    Вне UE'),
                ('Line', '480,505', speaker+'     '+words)):
            script += f'Dialogue: 0,{stamp(i)},{stamp(i+1)},{style},,0,0,0,,'
            script += r'{\pos('+coord+')}'+body+'\n'
    (work/'frames.txt').write_text(''.join(sequence), encoding='utf-8')
    (work/'lines.ass').write_text(script, encoding='utf-8')
    command = ['ffmpeg', '-loglevel', 'error', '-y', '-r', '12', '-f', 'concat', '-i', 'frames.txt',
               '-ss', str(args.start/12), '-i', str(args.wav.resolve()), '-vf',
               'scale=960:402:flags=lanczos,setsar=1,pad=960:540:0:69:0x0c1219,ass=lines.ass',
               '-c:v', 'libx264', '-threads', '2', '-crf', '16', '-pix_fmt', 'yuv420p',
               '-c:a', 'aac', '-b:a', '128k', '-movflags', '+faststart', '-t', str(len(keys)/12), 'FirstTake.mp4']
    subprocess.run(command, cwd=work, check=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ('folder', 'captions', 'wav'):
        parser.add_argument(key, type=Path)
    parser.add_argument('--start', type=int, default=0, help='First frame, zero based at 12 fps')
    main(parser.parse_args())
