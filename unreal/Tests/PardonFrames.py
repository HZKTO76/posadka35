"""№90. Кадры прогона и сопоставление трёх вариантов на одних отметках времени."""
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

scene, out = map(Path, sys.argv[1:])
gold, mint, paper = '#efbd76', '#88f4da', '#f5f4eb'
title = ImageFont.truetype('DejaVuSans-Bold.ttf', 21)
font = ImageFont.truetype('DejaVuSans.ttf', 16)


def sheet(name, columns, rows):
    img = Image.new('RGB', (12+502*len(columns), 78+246*len(rows)), '#0b1720')
    draw = ImageDraw.Draw(img)
    for j, text in enumerate(columns):
        draw.text((12+502*j, 10), text, mint if j else gold, font=title)
    draw.text((12, 45), '№90     /     Blender Cycles     /     Сетки, свет, позы и камеры из C++     /     Вне UE',
              paper, font=font)
    for i, row in enumerate(rows):
        for j, (plan, t, caption) in enumerate(row):
            x, y = 12+502*j, 77+246*i
            shot = Image.open(scene / f'{plan}t{t:.2f}.jpg')
            assert shot.size == (490, 204)
            img.paste(shot, (x, y))
            text = f'{t:.2f} с     /     {caption}'
            assert draw.textlength(text, font=font) < 490
            draw.text((x, y+210), text, paper, font=font)
    img.save(out / f'{name}.jpg', quality=81, optimize=True)


beats = [
    (1.10, 'Царёв у окна выдачи'),
    (3.73, 'Звонит адвокат Черемных'),
    (7.36, 'Пустая площадь'),
    (22.71, 'Вторая дорожка. Третий удар отстаёт'),
    (28.87, 'Царёв узнал часы у Гоши'),
    (32.35, 'Решение за игроком'),
    (42.72, 'Царёв кладёт диск на полку'),
    (44.52, 'Удержание E. Ещё можно отдёрнуть руку'),
    (45.52, 'За диском тянется рука с печаткой'),
    (46.89, 'За матовым стеклом'),
    (52.35, 'Маячки без сирены'),
    (58.41, 'Переход к Утюгу по Tab'),
    (63.72, 'Те самые часы'),
    (67.53, 'Второй арест в пентхаусе'),
    (70.49, 'Утюг поднимает руки'),
]
sheet('Pardon', ['Звонок без сирен', 'Октябрьская площадь', 'Харовск'],
      [[('', t, label) for t, label in beats[i:i+3]] for i in range(0, len(beats), 3)])

# Одинаковые секунды из трёх проходов. Реплики берутся из экспорта игры.
import csv

plans = (31, 32, 29)
lines = {}
for p in plans:
    with (scene / f'plan{p}.csv').open(encoding='utf-8', newline='') as log:
        lines[p] = {int(r['tick']): r['line'] for r in csv.DictReader(log)}
sheet('Calls', ['Отправил запись', 'Оставил звонок без ответа', 'Позвонил без улики'],
      [[(f'p{p}', t, lines[p][round(t*120)]) for p in plans] for t in (34.05, 36.78, 40.31, 61.54)])
