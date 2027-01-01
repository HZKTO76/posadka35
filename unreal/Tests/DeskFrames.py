"""№91. Кадры прогона и сопоставление трёх вариантов на одних отметках времени."""
import csv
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
    draw.text((12, 45), '№91     /     Blender Cycles     /     Сетки, свет, позы и камеры из C++     /     Вне UE',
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


def read(plan):
    with (scene / f'plan{plan}.csv').open(encoding='utf-8-sig', newline='') as f:
        return list(csv.DictReader(f))


def row(plan, t):
    at = plans[plan][round(120*t)]
    assert int(at['tick']) == round(120*t)
    return at


plans = {i: read(i) for i in (23, 22, 24)}
beats = [
    (0.52, 'Заниженный бит и Утюг'),
    (2.55, 'Двойной стук за стеной'),
    (3.83, 'Утюг узнаёт прокурора'),
    (7.31, 'Защита в обмен на диск'),
    (10.55, '«А что с другом?»'),
    (13.24, 'Царёв в соседней камере'),
    (19.54, 'Запись звонка Черемных'),
    (22.35, 'Утюг вслушивается в голос друга'),
    (25.11, 'Прокурор слышит обещание адвоката'),
    (37.07, '«Звонок в протокол. И номер»'),
    (38.59, 'Печать на документе'),
    (42.80, 'Рука на листе. Решение можно изменить'),
    (44.58, 'Утюг разворачивает лист к прокурору'),
    (49.55, '«Мой куплет у тебя остался?»'),
    (52.24, '«Рома уже передал всё Дюше»'),
]
shots = [('p24' if t in (37.07, 38.59, 44.58, 52.24) else '', t, text) for t, text in beats]
sheet('Desk', ['№91     /     Одно свободное место', 'Утюг   ·   вариант с записью', 'План 24   /   Кадры допроса'],
      [shots[i:i+3] for i in range(0, len(shots), 3)])

# Одинаковые моменты трёх прохождений. На 38,59 с режиссура ветвится.
rows = []
for t in (31.40, 34.73, 38.59, 44.58):
    cells = []
    for pick, plan in enumerate((23, 22, 24), 1):
        data = row(plan, t)
        assert int(data['pick']) == pick and int(data['matched']) == (pick == 1)
        if t == 44.58:
            assert .57 < float(data['turn']) < .60
            line = ('Друзья остаются вместе', 'Утюг ещё ничего не обещал', 'В деле обе фамилии')[pick-1]
        else:
            assert data['line'] and data['speaker']
            line = data['line']
        cells.append((f'p{plan}', t, line))
    rows.append(cells)
sheet('Answers', ['1     /     Ответить Царёву', '2     /     Выслушать условия', '3     /     Приобщить звонок'], rows)
