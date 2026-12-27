"""Звуки «Сарая» и мастерской из банков проекта. Границы петель и синхроимпульс соответствуют js/sound.js."""
from array import array
import json
import math
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / 'unreal/Content/PosadkaData/runtime/fx'
RATE = 48000
BANKS = {
    'fx1': ['gear.0', 'gear.1', 'tick.0', 'tick.1', 'on'],
    'fx2': ['road', 'wind', 'gwind', 'wtyre'] + [f'E{n}{load}' for n in (850, 1500, 2300, 3300, 4500, 6000) for load in 'CL'],
}


def export(bank, keys):
    source = ROOT / 'audio' / bank
    index = json.loads(source.with_suffix('.json').read_text(encoding='utf8'))
    data = subprocess.check_output([
        'ffmpeg', '-nostdin', '-v', 'error', '-i', str(source.with_suffix('.mp3')),
        '-af', 'pan=mono|c0=c0', '-ar', str(RATE), '-f', 'f32le', '-',
    ])
    samples = array('f')
    samples.frombytes(data)
    if sys.byteorder != 'little':
        samples.byteswap()
    marker = next((i for i, x in enumerate(samples) if abs(x) >= 0.3), None)
    if marker is None or marker > RATE // 5:
        raise ValueError(f'{bank} — нет синхроимпульса')
    # Во втором банке Web Audio добавляет по 120 мс вне петли. Экспортируем саму петлю.
    offset = marker - round(RATE * 0.05)
    for key in keys:
        start, length = index[key]
        pos = math.floor(start * RATE + 0.5) + offset
        count = math.floor(length * RATE + 0.5)
        if pos < 0 or count < 1 or pos + count > len(samples):
            raise ValueError(f'{bank} — неверный диапазон {key}')
        clip = array('h', (max(-32768, min(32767, round(x * 32768))) for x in samples[pos:pos + count]))
        rms = math.sqrt(sum(x*x for x in clip) / count)
        if not rms:
            raise ValueError(f'{key} — тишина')
        print(f'{key:8} {count:6} samples, {20 * math.log10(rms / 32768):6.1f} dBFS RMS')
        if sys.byteorder != 'little':
            clip.byteswap()
        (OUT / (key + '.pcm')).write_bytes(clip.tobytes())


if __name__ == '__main__':
    OUT.mkdir(parents=True, exist_ok=True)
    for name, clips in BANKS.items():
        export(name, clips)
