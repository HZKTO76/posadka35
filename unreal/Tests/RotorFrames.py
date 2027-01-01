"""Снимки Blender по геометрии из C++ на двух путях №88."""
import sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

scene, out = map(Path,sys.argv[1:])
gold, mint, paper = '#efbd76', '#88f4da', '#f5f4eb'
title = ImageFont.truetype('DejaVuSans-Bold.ttf', 21)
font = ImageFont.truetype('DejaVuSans.ttf', 16)


def sheet(name, a, b, rows):
    img = Image.new('RGB', (1016, 78+246*len(rows)), '#0b1720')
    draw = ImageDraw.Draw(img)
    draw.text((13,10),a,gold,font=title)
    draw.text((515,10),b,mint,font=title)
    draw.text((13,45),'№88     /     Blender Cycles     /     Сетки, свет и позы из C++     /     Вне UE',paper,font=font)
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



sheet('Rotor','ВЕРТУШКА     /     ГЛАВА 5','ХАРОВСК     /     КУБЕНА',[
    [(scene,1.02,'Временная площадка на поле'),(scene,7.31,'Царёв ждёт друга')],
    [(scene,10.26,'Рокко за креслами'),(scene,13.08,'Ремень затяни. Как на ралли.')],
    [(scene,16.63,'Отрыв от поля'),(scene,22.45,'Не вздумай сводить на ходу.')],
    [(scene,25.25,'Да я уже куплет придумал.'),(scene,28.73,'Заход со стороны города')],
    [(scene,31.54,'Створ под носом вертолёта'),(scene,35.20,'Рома выходит на связь')]])

sheet('Choice','1     /     ДОЖДАТЬСЯ СВОИХ','2     /     ЛЕТЕТЬ ДАЛЬШЕ',[
    [(scene,46.10,'У меня уже был такой приказ.'),(scene,46.15,'Сейчас уйдём под берег.')],
    [(scene,49.69,'Какой?'),(scene,49.70,'Погоди, там же наши.')],
    [(scene,52.29,'Бросить своих. Ром, мы ждём.'),(scene,52.30,'Ещё круг, и нас всех заметят.')],
    [(scene,55.56,'Завелись! Идём за вами.'),(scene,55.57,'Тогда у воды вы одни.')]])
