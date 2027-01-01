"""№84. Сравнение двух решений и двух исходов у селектора."""
import csv
import sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

d, out = map(Path, sys.argv[1:3])
plans = {}
for n in (5, 12):
    with (d/f'plan{n}.csv').open(encoding='utf-8-sig', newline='') as f:
        plans[n] = list(csv.DictReader(f))
small = ImageFont.truetype('DejaVuSans.ttf', 16)
title = ImageFont.truetype('DejaVuSans-Bold.ttf', 23)
gold, mint, paper = '#efbd76', '#88f4da', '#f5f4eb'
out.mkdir(parents=True, exist_ok=True)


def sheet(name, caption, shots, compare=False):
    image = Image.new('RGB', (1016, 87+len(shots)*247), '#0b1720')
    draw = ImageDraw.Draw(image)
    draw.text((14, 10), '84    /    ЦЕНА ПОРУЧЕНИЯ       '+caption, paper, font=title)
    draw.text((15, 47), 'Blender Cycles    /    геометрия, позы и камеры проекта из C++    /    вне UE', mint, font=small)
    for i, pair in enumerate(shots):
        for j, (t, note) in enumerate(pair):
            x, y = 12+j*502, 78+i*247
            shot = Image.open(d/f't{t:.2f}.jpg')
            assert shot.size == (490, 204)
            image.paste(shot, (x, y))
            row = plans[12 if compare and j else 5][round(120*t)]
            cut = row['cut']
            if compare:
                assert int(row['pick']) == j+1
                if t >= 36.8:
                    assert int(row['matched']) == 1-j
            assert draw.textlength(note, font=small) <= 350
            draw.text((x, y+210), f'{t:05.2f} с    /    {cut}    '+note, gold if not j else paper, font=small)
    image.save(out/name, quality=78, optimize=True)


sheet('Price.jpg', 'СУДОХОДСТВО    /    ТРЕТИЙ ПРИЧАЛ', [
    [(1.56, 'Разговор у окна'), (4.42, '«За что те десять тысяч, Бать?»')],
    [(7.58, '«Я хотел от Гоши уйти»'), (10.38, 'Бронза из сумки')],
    [(13.31, '«Я его из больницы на себе тащил»'), (16.72, '«Ты знал, что к нам домой придут?»')],
    [(22.59, 'Утюг включает запись'), (34.42, 'Первый звонок')],
    [(36.56, 'Второй звонок'), (36.81, 'Дежурный слышит разговор')],
    [(43.24, 'Гоша предлагает сделку Царёву'), (46.18, '«Мой? Утюг из-за меня здесь»')],
    [(49.95, '«За двоих. Скажи при нём»'), (51.88, '«На причале слышат? За обоих»')],
    [(54.57, '«Этот кусок я точно не вырежу»'), (58.44, 'Перед подтверждением')],
])
sheet('Choice.jpg', 'ЗАПИСЬ И ВЫЗОВ      /      ОБА ПРОПУЩЕНЫ', [
    [(22.59, '«На запись, Бать»'), (22.60, '«Не отвечай. Дверь за тобой»')],
    [(36.81, 'Нажал E на втором звонке'), (36.82, 'Не открыл линию')],
    [(51.88, 'У сделки есть свидетель'), (51.89, 'Гоша договорился без свидетеля')],
    [(58.44, 'Батя за стеклом'), (58.45, 'Батя ушёл')],
], compare=True)
