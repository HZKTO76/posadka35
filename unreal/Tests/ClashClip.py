"""Превью плана 1, 201 кадр по 12 Гц. Запуск после ClashView.py."""
import argparse
import csv
from pathlib import Path
import subprocess
import numpy as np


def assemble(folder, output):
    # Стартовые тики из игрового обработчика, отрезаем хвост старого
    # звука при повторном использовании того же канала, как в BendSound.
    samples = 201*4000
    stereo = np.zeros((3, samples, 2), np.int32)
    with (folder/'signals.csv').open() as f:
        signals = [(int(t), int(k)) for t, k in csv.reader(f)]
    if [k for _, k in signals] != [7, 1, 2, 3, 8, 4, 9, 6]:
        raise ValueError('Expected plan 1')
    for tick, cue in signals:
        raw = np.fromfile(folder/f'cue{cue}.pcm', '<i2').reshape(-1, 2)
        channel = 2 if cue >= 7 else int(cue in (3, 5))
        offset = tick*400
        n = min(len(raw), samples-offset)
        stereo[channel, offset:] = 0
        stereo[channel, offset:offset+n] = raw[:n]
    mix = stereo.sum(axis=0)
    assert np.abs(mix).max() < 32768
    mix.astype('<i2').tofile(folder/'scene.pcm')
    # Титры поясняют нажатия в контрольном дубле, это не Canvas из UE.
    labels = [(0, 'Витя догоняет конвой'), (480, 'ЦАРЁВ     /     E    Схватиться за поручень'),
              (660, 'Царёв удержался'), (798, 'Утюг добирается до двери'),
              (1110, 'TAB    Передать ход Утюгу'), (1145, 'УТЮГ     /     E    Потянуть скобу'),
              (1309, 'Дверь открыта'), (1650, 'Витя остановился слева от фургона')]
    overlay = ['pad=480:270:0:34:0x0c151e',
               "drawtext=font='DejaVu Sans':text='№92   /   КОНВОЙ                 BLENDER 4.3    •    ВНЕ UE':x=14:y=10:fontsize=13:fontcolor=0xa8d1df"]
    for (start, label), end in zip(labels, [t for t, _ in labels[1:]]+[2010]):
        overlay.append(f"drawtext=font='DejaVu Sans':text='{label}':x=14:y=244:fontsize=14:"
                       f"fontcolor=0xffe0a2:enable='gte(t,{start/120})*lt(t,{end/120})'")
    command = ['ffmpeg', '-loglevel', 'error', '-y', '-f', 'image2pipe', '-framerate', '12',
               '-c:v', 'mjpeg', '-i', '-', '-f', 's16le', '-ar', '48000', '-ac', '2',
               '-i', str(folder/'scene.pcm'), '-vf', ','.join(overlay), '-c:v', 'libx264',
               '-preset', 'medium', '-crf', '26', '-pix_fmt', 'yuv420p', '-c:a', 'aac',
               '-b:a', '64k', '-movflags', '+faststart', str(output)]
    subprocess.run(command, input=b''.join((folder/f't{i}.jpg').read_bytes()
                                          for i in range(0, 2010, 10)), check=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('scene', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    assemble(args.scene, args.output)
