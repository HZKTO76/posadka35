"""№83. Лист раскадровки и два варианта передачи слова."""
import csv
import sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

d, out = map(Path, sys.argv[1:3])
with (d/'plan9.csv').open(encoding='utf-8-sig', newline='') as f:
    plan = list(csv.DictReader(f))
small = ImageFont.truetype('DejaVuSans.ttf', 16)
title = ImageFont.truetype('DejaVuSans-Bold.ttf', 23)
gold, mint, paper = '#efbd76', '#88f4da', '#f5f4eb'
out.mkdir(parents=True, exist_ok=True)


def sheet(name, caption, shots):
    image = Image.new('RGB', (1016, 87+len(shots)*247), '#0b1720')
    draw = ImageDraw.Draw(image)
    draw.text((14, 10), '83    /    ЧУЖАЯ БРОНЗА       '+caption, paper, font=title)
    draw.text((15, 47), 'Blender Cycles    /    геометрия, позы и камеры проекта из C++    /    вне UE', mint, font=small)
    for i, pair in enumerate(shots):
        for j, (t, note) in enumerate(pair):
            x, y = 12+j*502, 78+i*247
            shot = Image.open(d/f't{t:.2f}.jpg')
            assert shot.size == (490, 204)
            image.paste(shot, (x, y))
            cut = plan[round(120*t)]['cut']
            draw.text((x, y+210), f'{t:05.2f} с    /    {cut}    '+note, gold if not j else paper, font=small)
    image.save(out/name, quality=85, optimize=True)


sheet('Wharf.jpg', 'ДОМ СУДОХОДСТВА', [
    [(1.65, 'У окна выдачи'), (4.33, '«Бать, а чей был перстень?»')],
    [(16.75, 'Бронза из «Старлета»'), (19.02, 'Утюг сверяет номер')],
    [(25.73, 'Гоша открывает дверь'), (36.70, 'Царёв узнаёт перстень')],
    [(43.24, 'Признание за стеклом'), (45.94, '«А нас с другом послал за сумкой»')],
])
sheet('Signal.jpg', 'БЕЗ СИГНАЛА     /     TAB И E', [
    [(26.70, 'Рука на диске'), (26.71, 'Утюг отвлекает Гошу')],
    [(28.30, 'Диск остался на виду'), (28.29, 'Царёв сдвинул диск к краю')],
    [(30.64, 'Говорит Царёв'), (30.63, 'Слово у Утюга')],
])
