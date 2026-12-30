"""«На спор». Монтаж семи стоп-кадров Cycles для успешной записи обеих дорожек.
python3 Tests/EncoreBoard.py <shots> <bet.wav> <output>
Нужны C++20 (CXX), FFmpeg (drawtext, libx264, AAC), DejaVu Sans и ffprobe.
"""
import argparse
import json
import os
import subprocess
import tempfile
from pathlib import Path

NAMES = ('1.5', '4.4', '7.65', '8.86', '10.2', '12.2', '15.2')
FPS = 20
# Реплики и границы склеек берём из той же ветки, что используется в игре.
# На 8,25 с Царёв нажимает E. Через один кадр видим результат, в 8,86 с
# звучит бубенец из bet.wav. Вторая дорожка оставлена в мастер-записи.
READ_TAKE = r"""
#include "PosadkaEncorePose.h"
#include <cstdio>
int main()
{
    using namespace PosadkaStory;
    Encore Scene;
    Scene.Start(Hero::Tsarev,Job::Kept,false);
    for (int I=0;I<320;++I)
    {
        Scene.Time=I/20.;
        const auto Shot=PosadkaEncore::Camera(Scene.Time);
        std::printf("%d\t%s\t%s\t%s\n",Shot.Cut,Scene.Speaker()==Hero::Tsarev ? "Царёв":"Утюг",
                    Scene.Line(),Scene.Prompt());
        Scene.Advance(1./20.,I==165,false,false);
        if (I==165 && !Scene.Sampled) return 1;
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


def video_frames(images, dest):
    exe = dest/('captions.exe' if os.name == 'nt' else 'captions')
    source = Path(__file__).resolve().parents[1]/'Source'/'Posadka35'
    subprocess.run([os.environ.get('CXX', 'c++'), '-std=c++20', '-I', str(source), '-x', 'c++', '-',
                    '-o', str(exe)], input=READ_TAKE.encode('utf-8'), check=True)
    lines = subprocess.check_output([str(exe.resolve())]).decode('utf-8').splitlines()
    if len(lines) != FPS*16:
        raise ValueError('Unexpected length of the C++ scene')
    marks = [i for i, line in enumerate(lines) if not i or line != lines[i-1]]+[len(lines)]
    # Титры набираются один раз на каждый отдельный план или смену реплики.
    duration = []
    for i, (start, stop) in enumerate(zip(marks, marks[1:])):
        shot, name, words, cue = lines[start].split('\t')
        index = int(shot)
        accent = GOLD if name == 'Царёв' else MINT
        layers = [f'[0:v]scale=1440:602:flags=lanczos,setsar=1,pad=1440:810:0:92:{BG}',
                  text('На спор', 30, 42, 44, WHITE, True),
                  text(cue, 23, RIGHT, 44, GOLD, True),
                  box(42, 715, 4, 32, accent), text(name, 27, 64, 730, accent, True),
                  text(words, 30, 215, 730),
                  text(ORIGIN, 19, 42, 782, DIM),
                  text('YA TSAREV    ·    Эффекты C++    ·    Без озвучки реплик', 19, RIGHT, 782, DIM)]
        path = dest/f'{i}.png'
        picture([images[index]], ','.join(layers), path)
        duration.append((path, stop-start))
    return duration


def mux(frames, audio, dest, crf):
    # Длительность каждого плана в целых кадрах убирает округления concat
    # на последнем стоп-кадре и точно сохраняет границы QTE.
    inputs = []
    for path, count in frames:
        inputs.extend(['-threads', '1', '-loop', '1', '-framerate', '20',
                       '-t', str(count/FPS), '-i', str(path)])
    graph = ''.join(f'[{i}:v]' for i in range(len(frames)))+f'concat=n={len(frames)}:v=1:a=0[v]'
    run(*inputs, '-i', str(audio), '-filter_complex', graph, '-map', '[v]', '-map', f'{len(frames)}:a:0',
        '-c:v', 'libx264', '-pix_fmt', 'yuv420p', '-threads', '3', '-preset', 'veryfast',
        '-r', '20', '-crf', str(crf), '-c:a', 'aac', '-b:a', '144k', '-movflags', '+faststart',
        '-t', '16', str(dest/'OnTheBet.mp4'))


def build(shots, wav, out):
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
    names = ['Utug.jpg', 'OnTheBet.jpg', 'OnTheBet.mp4']
    with tempfile.TemporaryDirectory(dir=out) as folder:
        dest = Path(folder)
        galleries(images, dest)
        frames = video_frames(images, dest)
        for crf in (17, 21, 25):
            mux(frames, wav, dest, crf)
            total = sum((dest/name).stat().st_size for name in names)
            if total < 3_000_000:
                break
        streams = info(dest/'OnTheBet.mp4')
        if (int(streams['video']['nb_frames']) != 320 or
                any(abs(float(streams[k]['duration'])-16.) > .001 for k in ('audio', 'video'))):
            raise ValueError('Incorrect duration in muxed file')
        for name in names:
            (dest/name).replace(out/name)
        print(f'7 stills, 320 frames, 16 s, 1440x810, AAC, {total} bytes total')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ('shots', 'wav', 'out'):
        parser.add_argument(arg, type=Path)
    args = parser.parse_args()
    build(args.shots, args.wav, args.out)
