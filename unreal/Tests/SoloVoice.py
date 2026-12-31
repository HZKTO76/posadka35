"""№63. Голоса в готовом ролике Blender. Из unreal/ с C++20, FFmpeg и NumPy.
python3 -B Tests/SoloVoice.py Saved/SoloVoice [--dest Docs/Handoff/Solo]
Нужны Solo.mp4 и solo-cuts.csv из одного прогона SoloClip.py. Без Blender и сети.
"""
import argparse
import csv
import json
import os
from pathlib import Path
import re
import shutil
import subprocess

import numpy as np

ACTORS = {'Tsarev': 'ЦАРЁВ', 'Utug': 'УТЮГ', 'Victoria': 'ВИКТОРИЯ'}
FF = ['ffmpeg', '-v', 'error', '-nostdin']
SIZE = 900_000


def encode(movie, audio, target):
    # В исходном H.264 один срез на кадр. Меняем только подпись внизу,
    # сохраняя часы справа, и измеряем искажения над плашкой после кодека.
    banner = ("drawbox=x=0:y=326:w=496:h=32:color=0x0b1720:t=fill,"
              "drawtext=font='DejaVu Sans':text='№63   ·   Blender Cycles вне UE   ·   Голоса, шумы игры и r02.mp3'"
              ":x=14:y=335:fontsize=12:fontcolor=0xafc1ce")
    for crf, cap, buf, kbps in [(17, 108, 265, 80), (19, 94, 170, 72)]:
        subprocess.run([*FF, '-y', '-i', movie, '-f', 's16le', '-ar', '48000', '-ac', '2', '-i', audio,
                        '-map', '0:v:0', '-map', '1:a:0', '-vf', banner, '-c:v', 'libx264', '-pix_fmt', 'yuv420p',
                        '-preset', 'veryslow', '-threads', '3', '-crf', str(crf), '-maxrate', f'{cap}k',
                        '-bufsize', f'{buf}k', '-c:a', 'aac', '-b:a', f'{kbps}k', '-movflags', '+faststart', target],
                       check=True)
        if target.stat().st_size <= SIZE:
            break
    assert 0 < target.stat().st_size <= SIZE
    video, sound = json.loads(subprocess.check_output(['ffprobe', '-v', 'error', '-of', 'json',
                                                       '-show_streams', target]))['streams']
    assert video['codec_name'] == 'h264' and (video['width'], video['height']) == (576, 358)
    assert video['nb_frames'] == '168' and video['avg_frame_rate'] == '4/1'
    assert sound['codec_name'] == 'aac' and sound['sample_rate'] == '48000' and sound['channels'] == 2
    assert all(float(s['start_time']) == 0. and abs(float(s['duration'])-42.) < .001 for s in (video, sound))
    stats = subprocess.run(['ffmpeg', '-nostdin', '-i', movie, '-i', target, '-lavfi',
                            '[0:v]crop=576:326[a];[1:v]crop=576:326[b];[a][b]ssim', '-an', '-f', 'null', '-'],
                           check=True, stderr=subprocess.PIPE, text=True)
    score = float(re.search(r'SSIM .*All:([0-9.]+)', stats.stderr)[1])
    assert score > .98
    print(f'{target.name}   {target.stat().st_size} bytes   SSIM 576x326: {score}')


def decoded(movie):
    raw = subprocess.check_output([*FF, '-i', movie, '-map', '0:a:0', '-f', 'f32le', '-'])
    stereo = np.frombuffer(raw, '<f4').reshape(-1, 2)
    assert 42*48000 <= len(stereo) < 42*48000+1024 and np.abs(stereo).max() < 1.
    return stereo[:42*48000].mean(axis=1, dtype=float)


def check(args, source, movie, audio, report):
    with (args.source/'solo-cuts.csv').open(encoding='utf-8-sig', newline='') as file:
        cuts = [r for r in csv.DictReader(file) if r['plan'] == '3' and r['line']]
    with report.open(encoding='utf-8-sig', newline='') as file:
        lines = list(csv.DictReader(file))
    assert len(cuts) == len(lines) == len({r['key'] for r in lines}) == 14
    mix = np.fromfile(audio, '<i2').reshape(42*48000, 2).mean(axis=1)/32768.
    heard = decoded(movie)
    # В Live нет речи. Сравниваем фрагмент с прежней звуковой дорожкой,
    # чтобы заметить сдвиг музыки даже при совпадении начала и конца ролика.
    live = slice(17600*48, 24800*48)
    music = np.corrcoef(decoded(source)[live], heard[live])[0, 1]
    assert music > .9
    scores = []
    for cut, line in zip(cuts, lines):
        ms = int(line['start_ms'])
        assert ms == round(float(cut['seconds'])*1000) and line['phase'] == cut['phase']
        assert line['line'] == cut['line'] and ACTORS[line['speaker']] == cut['speaker']
        voice = np.fromfile(args.voices/(line['key']+'.pcm'), '<i2')
        assert len(voice) == int(line['pcm_frames_24k']) <= 24*int(line['window_ms'])
        slot = slice(ms*48, ms*48+len(voice)*2)
        a, b = mix[slot], heard[slot]
        # Максимум взаимной корреляции с игровым миксом на нулевом сдвиге.
        assert np.argmax([np.sum(a*np.roll(b, j)) for j in range(-4, 5)]) == 4
        score = np.corrcoef(a, b)[0, 1]
        # У Виктории в C++ телефонный фильтр. Сверяем и с исходным моно.
        raw = np.corrcoef(voice, b[::2])[0, 1]
        assert score > .94 and raw > (.6 if line['speaker'] == 'Victoria' else .9)
        scores.append(score)
    print(f'14/14 cues, min AAC correlation {min(scores):.5f}, live {music:.5f}, mono peak {abs(heard).max():.5f}')


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('work', type=Path)
    cli.add_argument('--source', type=Path, default=Path('Docs/Handoff/Solo'))
    cli.add_argument('--voices', type=Path, default=Path('Content/PosadkaStory/Voices/63'))
    cli.add_argument('--music', type=Path, default=Path('Content/PosadkaStory/Music/r02.mp3'))
    cli.add_argument('--dest', type=Path)
    args = cli.parse_args()
    args.work.mkdir(parents=True, exist_ok=True)
    tool, audio = args.work/'SoloVoice', args.work/'solo.s16'
    movie, report = args.work/'SoloVoice.mp4', args.work/'solo-voice.csv'
    source = args.source/'Solo.mp4'
    subprocess.run([os.environ.get('CXX', 'c++'), '-std=c++20', '-O1', '-pipe', '-UNDEBUG', '-Wall', '-Wextra',
                    '-Werror', '-Wshadow', '-pedantic', '-ISource/Posadka35', 'Tests/SoloVoice.cpp',
                    'Source/Posadka35/PosadkaMaster.cpp', '-o', tool], check=True)
    subprocess.run([tool, args.voices, args.music, audio, report], check=True)
    encode(source, audio, movie)
    check(args, source, movie, audio, report)
    if args.dest and args.dest.resolve() != args.work.resolve():
        args.dest.mkdir(exist_ok=True, parents=True)
        for file in (movie, report):
            shutil.copyfile(file, args.dest/file.name)


if __name__ == '__main__':
    main()
