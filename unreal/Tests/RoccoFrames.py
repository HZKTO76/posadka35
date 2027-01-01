"""Снимки Blender по двум версиям C++ с одними камерами."""
import sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

scene, before, out = map(Path,sys.argv[1:])
gold, mint, paper = '#efbd76', '#88f4da', '#f5f4eb'
title = ImageFont.truetype('DejaVuSans-Bold.ttf', 21)
font = ImageFont.truetype('DejaVuSans.ttf', 16)


def sheet(name, a, b, rows):
    img = Image.new('RGB', (1016, 78+246*len(rows)), '#0b1720')
    draw = ImageDraw.Draw(img)
    draw.text((13,10),a,gold,font=title)
    draw.text((515,10),b,mint,font=title)
    draw.text((13,45),'№87     /     Blender Cycles     /     Сетки, свет и позы из C++     /     Вне UE',paper,font=font)
    for i,row in enumerate(rows):
        for j,(folder,t,caption) in enumerate(row):
            x, y = 12+502*j, 77+246*i
            shot = Image.open(folder / f't{t:.2f}.jpg')
            assert shot.size == (490,204)
            img.paste(shot,(x,y))
            text = f'{t:.2f} с     /     {caption}'
            assert draw.textlength(text,font=font)<490
            draw.text((x,y+210),text,paper,font=font)
    img.save(out / f'{name}.jpg',quality=81,optimize=True)


sheet('Compare','РОККО     /     ДО ПРАВКИ','ПОСЛЕ     /     ТА ЖЕ КАМЕРА',[
    [(before,1.01,'Дорожка в тени'),(scene,1.01,'Исправлены нормали покрытия')],
    [(before,26.91,'Кисть слишком низко'),(scene,26.91,'Утюг протягивает ладонь')],
    [(before,36.44,'Рокко не дотянулся'),(scene,36.44,'Нос у кончиков пальцев')]])
sheet('Rocco','РОККО, КО МНЕ     /     ГЛАВА 5','УТЮГ     /     ХАРОВСК',[
    [(scene,1.01,'Площадка стадиона'),(scene,4.01,'Утюг отвечает Роме')],
    [(scene,7.01,'У ограды'),(scene,10.02,'Утюг присел')],
    [(scene,24.54,'Реакция на салют'),(scene,26.91,'Второй свисток')],
    [(scene,30.21,'Рокко идёт к выходу'),(scene,33.67,'Утюг провожает его взглядом')],
    [(scene,31.64,'Вариант с демкой Царёва'),(scene,36.44,'Рокко узнал голос')]])
