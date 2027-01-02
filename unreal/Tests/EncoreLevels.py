"""Draw the actual component gains from KeysTakes.sh. No audio is generated."""
import csv
from pathlib import Path
import sys


def draw(source, output):
    with source.open(encoding="utf8", newline="") as handle:
        rows = list(csv.DictReader(handle))
    if len(rows) != 1920:
        raise ValueError("Expected two 16 s takes at 60 Hz")
    parts = ['<svg xmlns="http://www.w3.org/2000/svg" width="1060" height="520" viewBox="0 0 1060 520">',
             '<rect width="1060" height="520" fill="#0e1b27"/>',
             '<g font-family="DejaVu Sans, sans-serif" fill="#d9e8f2">']

    def label(x, y, content, size=16, color="#d9e8f2", align="start"):
        parts.append(f'<text x="{x}" y="{y}" font-size="{size}" fill="{color}" text-anchor="{align}">{content}</text>')

    label(28, 41, "На спор    /    Громкость фона под голосами", 24)
    label(1028, 40, "Стенд C++   ·   60 Гц   ·   Вне UE", 16, "#adc3d7", "end")
    for start, end, role in ((0, 3.2, "Царёв"), (3.2, 6.4, "Утюг"), (6.4, 9.4, "Царёв"),
                             (9.4, 14, "Куплет"), (14, 16, "Царёв")):
        parts.append(f'<rect x="{110+56*start:g}" y="70" width="{56*(end-start)-2:g}" height="35" fill="#1f3647"/>')
        label(109+28*(start+end), 93, role, 16, "#ffcf91" if role == "Куплет" else "#d9e8f2", "middle")
    for group, (mix, caption) in enumerate((("duet", "Дубль для двоих"), ("solo", "Публикация в чате"))):
        data = [r for r in rows if r["mix"] == mix]
        if [int(r["frame60"]) for r in data] != list(range(960)):
            raise ValueError("Missing or repeated frame")
        if not all(r["started"] == "1" for r in data if r["requested_voice"]):
            raise ValueError("Cannot compare without the original voices")
        level = [float(r["bed_gain"]) for r in data]
        if min(level) != .25 or max(level) != 1 or min(level[564:840]) != 1:
            raise ValueError("Invalid gain or ducking during the verse")
        top = 155 + group * 158
        label(110, top-19, caption, 18, "#80eee3")
        parts.append(f'<rect x="636.4" y="{top}" width="257.6" height="91" fill="#312c2c"/>')
        for value in (100, 50, 25):
            y = top + (100-value)*1.2
            label(94, y+6, f"{value} %", 15, "#aec2d3", "end")
            parts.append(f'<path d="M110 {y}H1006" stroke="#466070" stroke-dasharray="4 4"/>')
        points = " ".join(f"{110+56*i/60:.1f},{top+120*(1-v):.1f}" for i, v in enumerate(level)
                          if i in (0, 959) or v != level[i-1] or v != level[i+1])
        parts.append(f'<polyline points="{points}" fill="none" stroke="#67e7da" stroke-width="2.5"/>')
    for sec in range(0, 17, 2):
        label(110+56*sec, 440, f"{sec} с", 15, "#aec2d3", "middle")
    label(28, 480, "Линия показывает коэффициент громкости музыки и шумов. Голоса воспроизводятся отдельно.", 16)
    label(28, 505, "Источник — команды UpdateKeysAudio и пять PCM проекта. Выход звукового устройства не измерялся.", 15, "#adc3d7")
    output.write_text("\n".join(parts+["</g></svg>\n"]), encoding="utf8")


if __name__ == "__main__":
    draw(Path(sys.argv[1]), Path(sys.argv[2]))
