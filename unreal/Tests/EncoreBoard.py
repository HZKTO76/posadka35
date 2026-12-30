"""«На спор». Галерея и мобильная версия анимированной сцены Cycles.
python3 Tests/EncoreBoard.py <shots> <bet.wav> <output> [--motion <frames>]
Нужны C++20 (CXX), FFmpeg (drawtext, libass, libx264, AAC), DejaVu Sans и ffprobe.
"""
import argparse
import json
import os
import subprocess
import tempfile
from pathlib import Path
from FirstClip import HEADER

NAMES = ('1.5', '4.4', '7.65', '8.86', '10.2', '12.2', '15.2')
FPS = 15
# Реплики и границы склеек берём из той же ветки, что используется в игре.
# После сигнала Царёв нажимает E. Через один кадр видим результат, в 8,86 с
# звучит бубенец из bet.wav. Вторая дорожка оставлена в мастер-записи.
READ_TAKE = r"""
#include "PosadkaEncorePose.h"
#include <cstdio>
int main()
{
    using namespace PosadkaStory;
    Encore Scene;
    Scene.Start(Hero::Tsarev,Job::Kept,false);
    Scene.Time=.5/15.;
    for (int I=0;I<240;++I)
    {
        const auto Shot=PosadkaEncore::Camera(Scene.Time);
        std::printf("%d\t%s\t%s\t%s\n",Shot.Cut,Scene.Speaker()==Hero::Tsarev ? "Царёв":"Утюг",
                    Scene.Line(),Scene.Prompt());
        Scene.Advance(1./15.,I==123,false,false);
        if (I==123 && !Scene.Sampled) return 1;
    }
    return 0;
}
"""
BG, WHITE, GOLD, MINT, DIM = '0x10161c', '0xf6f4ec', '0xf3c989', '0x82d9cf', '0xb0bdc5'
ORIGIN = 'Стоп-кадры Blender Cycles    ·    Геометрия и позы C++    ·    Вне UE'
RIGHT = 'w-text_w-42'


def text(words, size, x, y, colour=WHITE, bold=False):
    # Все надписи локальные. Пути к пользовательским файлам не входят в граф.
    face = Path('/usr/share/fonts/truetype/dejavu')/('DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf')
    font = f"fontfile='{face}'" if face.is_file() else "font='DejaVu Sans'"
    return (f"drawtext={font}:text='{words}':expansion=none:fontsize={size}:"
            f"fontcolor={colour}:x={x}:y={y}-text_h/2")


def box(x, y, w, h, colour):
    return f'drawbox=x={x}:y={y}:w={w}:h={h}:color={colour}:t=fill'


def run(*args):
    subprocess.run(['ffmpeg', '-nostdin', '-loglevel', 'error', '-y',
                    '-filter_threads', '1', '-filter_complex_threads', '1', *args], check=True)


def info(path):
    cmd = ['ffprobe', '-v', 'error', '-show_entries',
           'stream=codec_type,duration,width,height,nb_frames,sample_rate,channels',
           '-of', 'json', str(path)]
    return {s['codec_type']: s for s in json.loads(subprocess.check_output(cmd))['streams']}


def picture(images, graph, dest):
    sources = [item for image in images for item in ('-threads', '1', '-i', str(image))]
    codec = ['-q:v', '2', '-pix_fmt', 'yuvj444p'] if dest.suffix == '.jpg' else []
    run(*sources, '-filter_complex', graph, '-frames:v', '1', '-threads', '1', *codec, str(dest))


def galleries(images, dest):
    picture([images[1]], ','.join([
        f'[0:v]scale=1536:642:flags=lanczos,setsar=1,pad=1536:728:0:0:{BG}',
        text('Утюг    /    На спор', 30, 42, 684, WHITE, True),
        text('Blender Cycles    ·    Геометрия и поза C++    ·    Вне UE', 22, RIGHT, 684, DIM),
    ]), dest/'Utug.jpg')
    cells = ((0, 'Царёв заметил, что звукач уснул.'),
             (1, 'Утюг держит слово и выходит в ушках.'),
             (3, 'По знаку Царёва Утюг звенит бубенцом.'),
             (6, 'Царёв сохраняет оба голоса.'))
    parts = [f'[{i}:v]scale=768:322:flags=lanczos,setsar=1[p{i}]' for i in range(4)]
    labels = ['[p0][p1][p2][p3]xstack=inputs=4:layout=0_0|788_0|0_394|788_394:fill='+BG,
              'pad=1632:986:38:94:'+BG,
              text('Посадка 35    /    На спор', 34, 38, 46, WHITE, True),
              text('Бокс БПАН    ·    Накануне сходки', 24, RIGHT, 46, GOLD)]
    for i, (n, title) in enumerate(cells):
        x, y = 38 + i%2*788, 446 + i//2*394
        labels.extend([text(NAMES[n].replace('.', ',')+' с', 21, x, y, GOLD, True),
                       text(title, 24, x+110, y)])
    labels.extend([box(38, 899, 1556, 2, '0x33434c'), text(ORIGIN, 22, 38, 940, DIM),
                   text('Раскадровка    /    16 с', 21, RIGHT, 940, DIM)])
    picture([images[n] for n, _ in cells], ';'.join(parts+[','.join(labels)]), dest/'OnTheBet.jpg')


def captions(dest):
    exe = dest/('captions.exe' if os.name == 'nt' else 'captions')
    source = Path(__file__).resolve().parents[1]/'Source'/'Posadka35'
    subprocess.run([os.environ.get('CXX', 'c++'), '-std=c++20', '-I', str(source), '-x', 'c++', '-',
                    '-o', str(exe)], input=READ_TAKE.encode('utf-8'), check=True)
    lines = subprocess.check_output([str(exe.resolve())]).decode('utf-8').splitlines()
    if len(lines) != FPS*16:
        raise ValueError('Unexpected length of the C++ scene')
    marks = [i for i, line in enumerate(lines) if not i or line != lines[i-1]]+[len(lines)]
    def stamp(index):
        t = round(index*100/FPS)
        return f'0:00:{t//100:02d}.{t%100:02d}'

    script = HEADER.replace('Sans,24,', 'Sans,28,').replace('Sans,18,', 'Sans,21,')
    for start, stop in zip(marks, marks[1:]):
        _, name, words, cue = lines[start].split('\t')
        shade = '&HB0E4FF&' if name == 'Царёв' else '&HD1E882&'
        speaker = r'{\b1\c'+shade+'}'+name+r'{\rLine}'
        # Оставляем полную ширину активного кадра, включая обе кисти и уши.
        for style, coord, body in (
                ('Cue', '24,34', cue), ('Tag', '936,34', 'НА СПОР    /    YA TSAREV    ·    Cycles вне UE'),
                ('Line', '480,504', speaker+'    '+words)):
            script += f'Dialogue: 0,{stamp(start)},{stamp(stop)},{style},,0,0,0,,'
            script += r'{\pos('+coord+')}'+body+'\n'
    (dest/'lines.ass').write_text(script, encoding='utf-8')


def compact(motion, audio, dest):
    for i in range(FPS*16):
        if not (motion/f'{i:04d}.png').is_file():
            raise ValueError(f'Missing Cycles frame {i}')
    captions(dest)
    target = dest/'OnTheBet.mp4'
    graph = ('hqdn3d=1:1:2:2,scale=640:268:flags=lanczos,setsar=1,'
             'pad=640:360:0:46:0x0c1219,ass=lines.ass')
    base = ['ffmpeg', '-nostdin', '-loglevel', 'error', '-y', '-filter_threads', '1',
            '-framerate', str(FPS), '-i', str(motion.resolve()/'%04d.png'), '-i', str(audio.resolve()),
            '-vf', graph, '-c:v', 'libx264', '-preset', 'slow', '-pix_fmt', 'yuv420p',
            '-threads', '2', '-t', '16', '-g', '45']
    for rate in (154, 142, 130):
        options = base+['-b:v', f'{rate}k', '-passlogfile', 'rate']
        subprocess.run(options+['-pass', '1', '-an', '-f', 'null', os.devnull], check=True, cwd=dest)
        subprocess.run(options+['-pass', '2', '-c:a', 'aac', '-b:a', '80k',
                                '-movflags', '+faststart', target.name], check=True, cwd=dest)
        if target.stat().st_size < 500000:
            break
    streams = info(target)
    if (target.stat().st_size >= 500000 or int(streams['video']['nb_frames']) != FPS*16 or
            streams['audio']['channels'] != 2 or streams['audio']['sample_rate'] != '48000' or
            any(abs(float(streams[k]['duration'])-16.) > .001 for k in ('audio', 'video'))):
        raise ValueError('Check size, stereo or duration in encoded scene')
    print(f'{FPS*16} Cycles frames, 16 s, 640x360, AAC, {target.stat().st_size} bytes')


def build(shots, wav, out, motion):
    images = [shots/(name+'.png') for name in NAMES]
    missing = [p.name for p in images if not p.is_file()]
    if missing:
        raise FileNotFoundError('Missing Cycles stills: '+', '.join(missing))
    if wav.name != 'bet.wav':
        raise ValueError('Use the successful YA TSAREV mix from Tests/EncoreFoley.cpp')
    sound = info(wav)['audio']
    if abs(float(sound['duration'])-16.) > .001 or sound['channels'] != 2 or sound['sample_rate'] != '48000':
        raise ValueError('Expected 16 seconds of stereo sound from Tests/EncoreFoley.cpp')
    out.mkdir(parents=True, exist_ok=True)
    names = ['Utug.jpg', 'OnTheBet.jpg']
    with tempfile.TemporaryDirectory(dir=out) as folder:
        dest = Path(folder)
        galleries(images, dest)
        if motion:
            compact(motion, wav, dest)
            names.append('OnTheBet.mp4')
        for name in names:
            (dest/name).replace(out/name)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ('shots', 'wav', 'out'):
        parser.add_argument(arg, type=Path)
    parser.add_argument('--motion', type=Path)
    args = parser.parse_args()
    build(args.shots, args.wav, args.out, args.motion)
