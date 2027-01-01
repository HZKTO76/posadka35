"""№82. Лист раскадровки и сравнение с первой настройкой взгляда и света на тех же камерах."""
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


def sheet(name, caption, shots, control=None):
    image = Image.new('RGB', (1016, 87+len(shots)*247), '#0b1720')
    draw = ImageDraw.Draw(image)
    draw.text((14, 10), '82    /    ГОСТИНЕЦ ОТ БАТИ       '+caption, paper, font=title)
    draw.text((15, 47), 'Blender Cycles    /    геометрия, позы и камеры проекта из C++    /    вне UE', mint, font=small)
    for i, pair in enumerate(shots):
        for j, (t, note) in enumerate(pair):
            x, y = 12+j*502, 78+i*247
            shot = Image.open((control if control and not j else d)/f't{t:.2f}.jpg')
            assert shot.size == (490, 204)
            image.paste(shot, (x, y))
            cut = plan[round(120*t)]['cut']
            draw.text((x, y+210), f'{t:05.2f} с    /    {cut}    '+note, gold if not j else paper, font=small)
    image.save(out/name, quality=85, optimize=True)


sheet('Gift.jpg', 'КАФЕ «ПРИВАЛ»', [
    [(1.50, 'Два чая у закрытого окна'), (7.10, 'Ключи под блюдцем')],
    [(16.50, 'Утюг отправляет Роме запись'), (22.90, 'Батя просит друга подождать')],
    [(25.40, 'Звон за дверью'), (27.95, 'Тот же вдох. Тот же ключ')],
    [(30.94, 'Успел. Утюг останавливает друга'), (30.95, 'Промах. Царёв подходит к двери')],
    [(33.32, 'Рома узнал Вику по записи'), (40.01, '«В этот раз сведём его вдвоём»')],
])
if len(sys.argv) == 4:
    sheet('Faces.jpg', 'ВЗГЛЯД И СВЕТ', [
        [(t, 'Первая настройка'), (t, 'После правок')]
        for t in (4.60, 10.70, 30.94, 33.32)
    ], Path(sys.argv[3]))
