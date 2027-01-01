"""№89. Кадры прогона и сопоставление трёх вариантов на одних отметках времени."""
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
    draw.text((12, 45), '№89     /     Blender Cycles     /     Сетки, свет, позы и камеры из C++     /     Вне UE',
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
    (9.92, 'Утюг идёт за Рокко'),
    (16.15, 'Царь, нашли груз Гоши!'),
    (21.41, 'Рокко! Настил рухнул!'),
    (28.75, 'Смена героя по Tab'),
    (31.56, 'Я здесь. Кто в воде?'),
    (34.62, 'Шкипер ранен. Рокко сносит.'),
    (38.11, 'Я свистну. Ты кидай шкиперу!'),
    (42.86, 'Царёв ждёт волну'),
    (44.24, 'Шкипер! Лови круг!'),
    (49.31, 'Рокко плывёт на свист Утюга'),
    (52.97, 'Царёв встречает шкипера у лестницы'),
    (56.45, 'Здесь. Носом мне в ладонь.'),
]
sheet('Landing', ['СОБАЧИЙ СЛУХ     /     ГЛАВА 5', 'ХАРОВСК     /     ПРИСТАНЬ'],
      [[('', t, line) for t, line in beats[i:i+2]] for i in range(0, len(beats), 2)])

paths = [
    (44.29, 'Бросок шкиперу', 'Бросок Рокко', 'Круг для шкипера'),
    (45.05, 'Круг лёг на воду', 'Рокко плывёт к кругу', 'Утюг готовится свистнуть'),
    (49.52, 'К лестнице', 'К трапу', 'Рокко плывёт на свист'),
    (53.47, 'Царёв помогает раненому', 'Пёс вышел на настил', 'Утюг присел у трапа'),
    (56.51, 'Остался ошейник', 'Рокко ищет шкипера', 'Рокко узнал Утюга'),
    (60.55, 'Шкипер жив', 'Рокко ждёт у воды', 'Оба на берегу'),
]
sheet('Choices', ['1     /     ШКИПЕР', '2     /     РОККО', '3     /     ОБА'],
      [[(p, row[0], label) for p, label in zip(('p33', 'p34', 'p35'), row[1:])] for row in paths])
