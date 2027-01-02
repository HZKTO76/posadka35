"""Из unreal/ выполнить python3 Tests/ReversalChart.py. Данные с двух проходов PivotPaths."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
from PivotCompare import load

root = Path('Docs/Handoff')
before = load(root/'PivotContact/After.csv')
after = load(root/'Reversal/Main.csv')
sheet = Image.new('RGB', (900, 464), '#101820')
draw = ImageDraw.Draw(sheet)
white, muted, gray, green = '#ecf6fe', '#a1b5c7', '#8699b3', '#6be2c0'


def label(x, y, text, size=16, fill=white, bold=False, anchor='lm'):
    font = ImageFont.truetype('DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf', size)
    draw.text((x, y), text, font=font, fill=fill, anchor=anchor)


label(30, 34, 'Разворот на 180°', 26, bold=True)
label(30, 70, 'Пиковая скорость скольжения подошвы, см/с     ·     Резкая смена курса на шаге', 17, muted)
for x, name, color in ((663, 'До', gray), (752, 'После', green)):
    draw.rectangle((x, 29, x+17, 38), fill=color)
    label(x+25, 34, name, fill=color, bold=True)

for hero, name in enumerate(('Царёв', 'Утюг')):
    x = 30+hero*437
    label(x, 118, name, 21, bold=True)
    for i, hz in enumerate((30, 60, 120)):
        y = 172+i*84
        label(x, y, str(hz)+' Гц', fill=muted)
        key = (hero, hz, 180, 0)
        assert before[key]['contacts'] == after[key]['contacts']
        for data, shift, color in ((before, -13, gray), (after, 13, green)):
            v = data[key]['peak_cm_s']
            start, end = x+75, x+75+round(v*.45)
            draw.rectangle((start, y+shift-8, end, y+shift+8), fill=color)
            label(end+8, y+shift, f'{v:.1f}'.replace('.', ','), fill=color, bold=True)
draw.line((30, 392, 870, 392), fill='#374555')
label(30, 418, 'Положительный поворот, четыре начальные фазы шага на каждого героя', fill=muted)
label(30, 444, 'Стенд C++ вне UE    /    PivotPaths    /    P35G + P35H', 14, green)
sheet.save(root/'Reversal/Turn.png', optimize=True)
