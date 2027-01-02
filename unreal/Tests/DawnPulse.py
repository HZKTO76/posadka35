"""Из unreal/ после DelightsSound.sh. Измерение пятого шага в номере Утюга."""
import array
import csv
import math
from pathlib import Path
import subprocess
import sys


def mix(exe, name, delay):
    data = subprocess.check_output([str(exe.resolve()), name, str(delay)])
    samples = array.array('h', data)
    if len(samples) != 6000 * 96:
        raise ValueError("Expected 6 s, 48 kHz, stereo PCM16")
    return samples


def levels(signal, clean):
    # Каждая точка усредняет 48 пар отсчётов. Общий фон вычитается до RMS.
    return [math.sqrt(sum((signal[j] - clean[j])**2 for j in range(i*96, (i+1)*96)) / 96)
            for i in range(3800, 4460)]


def measure(exe):
    clean = mix(exe, 'Clean', 0)
    normal, late = (levels(mix(exe, 'Duet', delay), clean) for delay in (0, 16))
    for rms, expected in ((normal, 3960), (late, 4125)):
        onset = next((i + 3800 for i, value in enumerate(rms) if value > 250), -1)
        if not expected <= onset < expected + 5:
            raise ValueError(f"Expected step at {expected} ms, recorded {onset} ms")
    out = csv.writer(sys.stdout, lineterminator='\n')
    out.writerow(['ms', 'normal_rms', 'late_rms'])
    out.writerows((3800 + i, round(u, 2), round(v, 2))
                  for i, (u, v) in enumerate(zip(normal, late)))


if __name__ == '__main__':
    measure(Path(sys.argv[1]))
