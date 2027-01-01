"""№86. Сравнение двух исходов на крыше."""
import csv
import sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

d, out = map(Path, sys.argv[1:3])
plans = {}
for n in (9, 18):
    with (d/f'plan{n}.csv').open(encoding='utf-8-sig', newline='') as f:
        plans[n] = list(csv.DictReader(f))
small = ImageFont.truetype('DejaVuSans.ttf', 16)
title = ImageFont.truetype('DejaVuSans-Bold.ttf', 23)
gold, mint, paper = '#efbd76', '#88f4da', '#f5f4eb'
out.mkdir(parents=True, exist_ok=True)


def sheet(name, caption, shots, compare=False):
    image = Image.new('RGB', (1016, 87+len(shots)*247), '#0b1720')
    draw = ImageDraw.Draw(image)
    draw.text((14, 10), '86    /    ВЫШЕ ТОЛЬКО КРЫША       '+caption, paper, font=title)
    draw.text((15, 47), 'Blender Cycles    /    геометрия, позы и камеры проекта из C++    /    вне UE', mint, font=small)
    for i, pair in enumerate(shots):
        for j, (t, note) in enumerate(pair):
            x, y = 12+j*502, 78+i*247
            shot = Image.open(d/f't{t:.2f}.jpg')
            assert shot.size == (490, 204)
            image.paste(shot, (x, y))
            row = plans[18 if compare and j else 9][round(120*t)]
            cut = row['cut']
            if compare:
                if t>=37.4:
                    assert int(row['pick'])==3-j
                if t>=21.8:
                    assert int(row['matched']) == 1-j
            assert draw.textlength(note, font=small) <= 350
            draw.text((x, y+210), f'{t:05.2f} с    /    {cut}    '+note, gold if not j else paper, font=small)
    image.save(out/name, quality=78, optimize=True)


sheet('Roof.jpg', 'ПЯТАЯ ГЛАВА   /   ХАРОВСК', [
    [(1.01, 'Выход на крышу'), (4.16, 'Гоша узнаёт гостя')],
    [(7.35, '«К утру вернёшь товар. Весь»'), (13.10, 'Утюг замечает люк')],
    [(16.25, '«Прижму на порыве»'), (20.51, 'За мгновение до порыва')],
    [(21.70, 'Лента вытянулась'), (21.98, 'Царёв прижал защёлку')],
    [(30.44, 'Луг Муг о команде Рокко'), (33.74, '«Два коротких. Запомнил»')],
    [(38.03, 'Рома на громкой связи'), (44.68, 'Царёв предупреждает об Утюге')],
    [(49.17, '«Спрячу её и вернусь за Утюгом»'), (51.73, '«Спасибо, Царь. Я слышал»')],
])
sheet('Choice.jpg', 'ЦАРЁВ    /    УТЮГ', [
    [(21.98, 'Тихо закрыли люк'), (21.99, 'Крышку подхватило ветром')],
    [(24.10, 'Узнали о Рокко'), (24.11, 'Луг Муг услышал лязг')],
    [(33.74, 'Утюг запомнил команду'), (33.75, '«Про пса я не расслышал»')],
    [(41.20, 'Царёв отвечает Роме'), (41.21, 'За рулём был Утюг. Отвечает он')],
    [(49.17, 'Рома вернётся за Утюгом'), (49.18, 'Читырка остаётся у башни')],
], compare=True)
