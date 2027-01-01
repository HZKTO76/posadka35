"""№85. Сравнение двух способов найти склейку."""
import csv
import sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

d, out = map(Path, sys.argv[1:3])
plans = {}
for n in (7, 16):
    with (d/f'plan{n}.csv').open(encoding='utf-8-sig', newline='') as f:
        plans[n] = list(csv.DictReader(f))
small = ImageFont.truetype('DejaVuSans.ttf', 16)
title = ImageFont.truetype('DejaVuSans-Bold.ttf', 23)
gold, mint, paper = '#efbd76', '#88f4da', '#f5f4eb'
out.mkdir(parents=True, exist_ok=True)


def sheet(name, caption, shots, compare=False):
    image = Image.new('RGB', (1016, 87+len(shots)*247), '#0b1720')
    draw = ImageDraw.Draw(image)
    draw.text((14, 10), '85    /    БАРСКАЯ МИЛОСТЬ       '+caption, paper, font=title)
    draw.text((15, 47), 'Blender Cycles    /    геометрия, позы и камеры проекта из C++    /    вне UE', mint, font=small)
    for i, pair in enumerate(shots):
        for j, (t, note) in enumerate(pair):
            x, y = 12+j*502, 78+i*247
            shot = Image.open(d/f't{t:.2f}.jpg')
            assert shot.size == (490, 204)
            image.paste(shot, (x, y))
            row = plans[16 if compare and j else 7][round(120*t)]
            cut = row['cut']
            if compare:
                assert int(row['pick']) == j+1
                if t >= 37:
                    assert int(row['matched']) == 1-j
            assert draw.textlength(note, font=small) <= 350
            draw.text((x, y+210), f'{t:05.2f} с    /    {cut}    '+note, gold if not j else paper, font=small)
    image.save(out/name, quality=78, optimize=True)


sheet('Grace.jpg', 'ПЯТАЯ ГЛАВА    /    У «СЕВЕРА»', [
    [(1.56, 'Ночной вид на город'), (4.33, '«Так мэра ты на крючке держал?»')],
    [(7.47, 'Гоша признаётся в шантаже'), (16.77, '«Долг ты уже списал. Нам обоим»')],
    [(28.53, 'Запись с телефонной линии'), (34.39, 'Царёв ждёт сигнала')],
    [(36.72, 'Метка подходит к стрелке'), (37.03, 'Нажатие на «Стоп»')],
    [(39.65, 'Утюг слышит своё имя'), (40.72, 'Проверяет реакцию друга')],
    [(43.32, '«Зачем тебе мой друг без меня?»'), (46.55, 'Гоша у окна')],
    [(49.54, '«Смотри ему в глаза. И повтори»'), (54.84, 'Шаги на крыше')],
])
sheet('Choice.jpg', 'ЗВОНОК      /      СКЛЕЙКА', [
    [(22.40, '«Кому ты звонил, пока мы ехали?»'), (22.41, '«Утюг, где он склеил плёнку?»')],
    [(25.31, 'Гоша уходит от ответа'), (25.32, 'Утюг вспоминает их мешап')],
    [(37.03, 'Царёв поймал метку'), (37.04, 'Плёнка ушла дальше')],
    [(39.65, '«Диск мне. Утюга оставьте здесь»'), (39.66, '«Проскочили. Дальше лента пустая»')],
    [(43.32, 'Вопрос об Утюге'), (43.33, 'Вопрос о розыске')],
], compare=True)
