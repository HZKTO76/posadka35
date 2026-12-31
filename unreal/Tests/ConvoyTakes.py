"""Сборка реплик №47 из уже записанных в ElevenLabs голосов проекта.

Из unreal/ — python3 -B Tests/ConvoyTakes.py ../audio/v Saved/Convoy/voices
Берём только речь, ключи ts идут после пометки «клон» в списке реплик.
Никакой отправки исходников, клонирования или обращения к сервису.
"""
from pathlib import Path
import argparse
import array
import hashlib
import json
import math
import subprocess
import sys

SOURCES = {
    "ts": "c31e365a0d50e4d9331a0e2206f40cc1bb20c2c174d750acae42e5baa96a5f70",
    "m7": "a07f29ce2d810a3e0a171c22d1a52f4d095baf0cc286aa37ce0ffc5fe12945ee",
    "m11": "f34e36394ab8a29b7e07d3587e2dcbb0345bebfd177795f318fe32169b6edd06",
    "e_kros": "db22e9ea6c04cb83aa40d22b6320512051d9f543d6c9cea836cfbdd8e99964e1"
}
TAKES = [
    ("start", "m7", "2", 7082, 3533),
    ("swap", "ts", "rovno", 189771, 2098),
    ("breakdown", "ts", "stoim", 159747, 2070),
    ("rescue", "e_kros", "11", 51631, 3009),
    ("solo", "ts", "greem", 202176, 2151),
    ("crew", "ts", "ponimayu", 204477, 1611),
    ("finish", "m11", "3", 10434, 729),
]


def convert(folder, out):
    index = json.loads((folder/"all.json").read_bytes())
    for name, expected in SOURCES.items():
        if hashlib.sha256((folder/(name+".mp3")).read_bytes()).hexdigest() != expected:
            raise ValueError(f"{name}.mp3 — изменилась запись. Проверьте границы.")
    out.mkdir(exist_ok=True, parents=True)
    print("key,bank,entry,start_ms,duration_ms,peak,rms,sha256")
    for key, bank, entry, start, duration in TAKES:
        row = index[bank][entry]
        if [round(t*1000) for t in row[:2]] != [start, duration]:
            raise ValueError(f"{key} — изменилась разметка")
        # Точное декодирование от начала без смещения на границу MP3-кадра.
        samples = array.array("h", subprocess.check_output([
            "ffmpeg", "-v", "error", "-i", folder/(bank+".mp3"),
            "-ss", f"{start}ms", "-t", f"{duration}ms", "-ar", "24000",
            "-ac", "1", "-f", "s16le", "-"]))
        if sys.byteorder != "little":
            samples.byteswap()
        if len(samples) != 24*duration or max(map(abs, samples)) < 500:
            raise ValueError(key)
        for i in range(144):
            gain = (1 - math.cos(i*math.pi/144))*.5
            samples[i] = round(samples[i]*gain)
            samples[-1-i] = round(samples[-1-i]*gain)
        peak = max(map(abs, samples))
        rms = math.sqrt(sum(x*x for x in samples)/len(samples))
        if sys.byteorder != "little":
            samples.byteswap()
        payload = samples.tobytes()
        dest = out/(key+".pcm")
        if dest.exists() and dest.read_bytes() != payload:
            raise FileExistsError(f"{dest} — сравните дубли в разных каталогах")
        if not dest.exists():
            dest.write_bytes(payload)
        print(key, bank, entry, start, duration, peak, round(rms,2),
              hashlib.sha256(payload).hexdigest(), sep=",")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    convert(args.source, args.output)
