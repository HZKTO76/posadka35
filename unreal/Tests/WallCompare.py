"""№43. Вторая половина сигнала до и после сведения, из выгрузки WallExport."""
from array import array
from math import log10, sqrt
from pathlib import Path
from subprocess import run
import sys


def compare(root):
    samples = array("h")
    with (root / "wall.s16").open("rb") as f:
        samples.frombytes(f.read())
    assert sys.byteorder == "little" and len(samples) == 40*96000
    # Первый канал включён в 10,5 с, сведение в 16. Сдвиг здесь общий для двух дублей.
    channels = [samples[(start+2020)*96:(start+5000)*96] for start in (10500, 16000)]
    assert channels[0][:910*96] == channels[1][:910*96]
    audio = array("h")
    picture = ['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 940 468" width="940" height="468">',
               '<title>Мастерская. Сравнение двух стереофрагментов PCM из C++ за последние 2,98 секунды</title>',
               '<rect width="940" height="468" fill="#101c24"/>',
               '<g font-family="DejaVu Sans,sans-serif" fill="#ebf5ff">',
               '<text x="45" y="44" font-size="24" font-weight="bold">За стенкой</text>',
               '<text x="893" y="42" text-anchor="end" font-size="16" fill="#8ae8d2">№43    /    ШИНОМОНТАЖ</text>']
    start = 2020
    left, width = 48, 834
    bins = 149  # 20 мс на положение
    for index, pcm in enumerate(channels):
        top = 97 + index*166
        label = ("Стена    /    исходная запись", "Сведение    /    после вычитания шума трубы")[index]
        picture.append(f'<text x="45" y="{top-15}" font-size="18" font-weight="bold">{label}</text>')
        picture.append(f'<rect x="46" y="{top}" width="839" height="103" rx="5" fill="#1d303e"/>')
        for ear, ink in enumerate(("#86e7cb", "#ffc074")):
            points = []
            for i in range(bins):
                block = pcm[i*1920+ear:(i+1)*1920:2]
                assert len(block) == 960
                rms = sqrt(sum(x*x for x in block)/len(block))
                level = max(-60., 20*log10(max(rms, .01)/32768))
                h = min(49., (level+60.))
                axis = top+51
                points.append(f'M{left+width*(i+.5)/bins:.1f} {axis}v{h if ear else -h:.1f}')
            picture.append(f'<path stroke="{ink}" stroke-width="3.9" d="{"".join(points)}"/>')
        # В аудиосравнении смягчаем только первый стык. График — PCM до огибающей.
        if index:
            audio.extend([0]*(440*96))
        for j in range(15*96):
            pcm[j] = round(pcm[j]*((j//2)/(15*48)))
        audio.extend(pcm)
    for t, label in ((3100, "Мотор стихает"), (3340, "Ключи справа"), (4220, "Стук слева")):
        x = left + width*(t-start)/2980
        anchor = "end" if t == 3100 else "start"
        for top in (97, 263):
            picture.append(f'<path stroke="#e5ebf2" stroke-width="1.1" stroke-dasharray="3 4" d="M{x:.1f} {top}v103"/>')
        picture.append(f'<text x="{x:.1f}" y="389" text-anchor="{anchor}" font-size="15">{label}</text>')
    picture.append('<text x="45" y="434" font-size="14" fill="#8ae8d2">Верх — левый канал</text>')
    picture.append('<text x="227" y="434" font-size="14" fill="#ffc074">Низ — правый</text>')
    picture.append('<text x="892" y="434" font-size="14" text-anchor="end">RMS за 20 мс    /    от −60 до −11 дБFS    /    C++ вне UE</text>')
    picture.append('</g></svg>')
    (root / "Takes.svg").write_text("\n".join(picture)+"\n", encoding="utf-8")
    assert len(audio) == 6400*96
    run(["ffmpeg", "-v", "error", "-y", "-f", "s16le", "-ar", "48000", "-ac", "2", "-i", "-",
         "-c:a", "aac", "-b:a", "80k", "-movflags", "+faststart", str(root / "Takes.m4a")],
        input=audio.tobytes(), check=True)


if __name__ == "__main__":
    compare(Path(sys.argv[1]))
