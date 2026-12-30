"""Visual check of two channels in approach.raw. Usage: python3 Tests/DitchReport.py Saved/Ditch"""
import csv
from html import escape
from math import sqrt
from pathlib import Path
import sys


def main(out):
    with (out/'listen.csv').open(encoding='utf-8') as f:
        rows = list(csv.DictReader(f))
    assert len(rows) == 800 and all(int(row['ms']) == 10*i for i, row in enumerate(rows))
    ink, faint, red, teal = '#edf5fb', '#aec3d2', '#ffb985', '#5fe6d3'
    lines = ['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1060 568" width="1060" height="568">',
             '<title>Поворот к машине Сани. Уровень звука у левого и правого уха</title>',
             '<rect width="1060" height="568" fill="#0b1721"/>',
             '<g font-family="DejaVu Sans,sans-serif">']

    def text(x, y, s, size=16, fill=ink, bold=False, end=False):
        anchor = 'end' if end else 'start'
        lines.append(f'<text x="{x}" y="{y}" fill="{fill}" text-anchor="{anchor}" '
                     f'font-size="{size}" font-weight="{700 if bold else 400}">{escape(s)}</text>')

    def rms(channel, start, stop):
        values = rows[start:stop]
        return sqrt(sum(float(r[channel])**2 for r in values)/len(values))

    def x(i):
        return 118+1.12*i

    text(44, 46, '05    /    МИНУС ОДИН', 17, red, True)
    text(1016, 46, 'ПОСАДКА 35     /     C++    ·    ВНЕ UE', 16, faint, end=True)
    text(44, 97, 'Откуда играет демка Сани?', 36, bold=True)
    text(44, 131, 'Слушатель идёт от обочины к машине и поворачивает камеру. Каждые четыре секунды бас пропадает.', 16, faint)
    for i in range(0, 801, 100):
        lines.append(f'<path d="M{x(i):.1f} 167v232" stroke="#283d49"/>')
        text(x(i)-6, 426, str(i//100)+(' с' if i == 800 else ''), 15, faint)
    for i in (230, 630):
        lines.append(f'<rect x="{x(i-18):.1f}" y="167" width="20.16" height="232" fill="#ac8660" opacity=".27"/>')
        lines.append(f'<path d="M{x(i):.1f} 167v232" stroke="#ffcf8d"/>')
    for j, (channel, label, tint) in enumerate([('left_rms', 'Л', teal), ('right_rms', 'П', red)]):
        bottom = 269+125*j
        text(50, bottom-28, label, 28, tint, True)
        points = ' '.join(f'{x(i):.1f},{bottom-rms(channel,i,i+2)/65:.1f}' for i in range(0, 800, 2))
        lines.append(f'<polygon points="118,{bottom} {points} 1014,{bottom}" fill="{tint}"/>')
    for i, left, right, tint in ((230, 'Слева', 44, teal), (630, 'Справа', 540, red)):
        l, r = [rms(k, i, i+8) for k in ('left_rms','right_rms')]
        time = f'{i/100:.2f}'.replace('.', ',')
        text(right, 481, f'{time} с   ·   {left}     {l:.0f} Л   /   {r:.0f} П', 20, tint, True)
    text(44, 533, 'RMS каналов PCM16 за 20 мс. Под графиком — за 80 мс после паузы. Источник — игровой r02 и шумы C++.', 15, faint)
    (out/'listen.svg').write_text('\n'.join(lines+['</g>', '</svg>','']), encoding='utf-8')


if __name__ == '__main__':
    main(Path(sys.argv[1]))
