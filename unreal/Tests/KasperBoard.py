"""Match C++ portrait pose captures. Use only source models from the project."""
import argparse
import json
from pathlib import Path

from PIL import Image, ImageDraw
from PortraitBoard import check, digest, font

LABELS = {'front': 'Анфас', 'angle': 'Три четверти', 'side': 'Профиль', 'wear': 'Посадка футболки',
          'glasses': 'Оправа и линзы', 'closed': 'Моргание', 'full': 'В полный рост'}


def verify(data, views):
    record = json.loads((views/'cameras.json').read_text())
    bake = json.loads((data/'kasper.json').read_text())
    for name, sha in bake['outputs'].items():
        check(digest(data/name) == sha, name)
    check(bake['outputs']['runtime/kasper.rig'] == record['rig'], 'rig')
    for name, sha in record['maps'].items():
        check(bake['outputs']['kasper/'+name] == sha, name)
    for key, desc in record['views'].items():
        pose = data/('closed.bin' if key == 'closed' else 'neutral.bin')
        check(digest(pose) == desc['pose_sha'], key+' pose')
        check(digest(views/(key+'.png')) == desc['image_sha'], key+' image')
    sections = bake['sections'].values()
    vertices = sum(s['vertices'] for s in sections)
    triangles = sum(s['triangles'] for s in sections)
    return dict(bake=bake, render=record, vertices=vertices, triangles=triangles,
                bytes=(data/'runtime/kasper.rig').stat().st_size)


def report(left, right, out, fit=None):
    labels = LABELS
    captions = ('ДО     /     Первый импорт', 'ПОСЛЕ     /     Подгонка по референсам')
    if fit == 'lower':
        labels = dict(legs='Брюки', belt='Пояс спереди', seat='Посадка сзади',
                      shoes='Обувь', heels='Пятки', standing='В полный рост')
        captions = ('ДО     /     191fa71', 'ПОСЛЕ     /     Брюки и обувь')
    elif fit == 'upper':
        labels = dict(figure='Силуэт', turn='Три четверти', chest='Плечи и горловина',
                      collar='Воротник и цепочка', cuff='Рукав', grip='Кисть', standing='В полный рост')
        captions = ('ДО     /     191fa71', 'ПОСЛЕ     /     Стойка и одежда')
    elif fit == 'arms':
        labels = dict(wrist='Запястье', wristR='Вторая кисть', grip='Пальцы',
                      elbow='Предплечье', figure='Общий вид')
        captions = ('ДО     /     e66f946', 'ПОСЛЕ     /     Кожа рук и нормали')
    elif fit == 'summary':
        labels = dict(figure='Стойка, одежда и руки')
        captions = ('ДО     /     191fa71', 'ПОСЛЕ     /     Итоговая подгонка')
    elif fit == 'focus':
        labels = dict(aligned='Направление взгляда', open='Взгляд крупным планом')
        captions = ('ДО     /     Обычный взгляд', 'ПОСЛЕ     /     На объектив портретной камеры')
    elif fit in ('lids', 'eye-detail'):
        names = dict(rest='Веки в покое', tear='Внутренний угол глаза', sweep='Внешний угол глаза',
                     seal='Сомкнутые веки', night='Ночной свет', bay='Свет мастерской',
                     grey='Серый образ', shades='В очках')
        if fit == 'eye-detail':
            names.update(iris='Глаз крупным планом', oblique='Взгляд сбоку', aligned='Портрет при дневном свете')
        a = json.loads((left.with_name(left.name+'Frames')/'cameras.json').read_text())
        labels = {k: names[k] for k in a['views']}
        captions = ('ДО     /     2d291b3', 'ПОСЛЕ     /     Нормали век')
        if fit == 'eye-detail':
            captions = ('ДО     /     ebee794', 'ПОСЛЕ     /     Ресницы и поверхность глаза')
    elif fit in ('ramen', 'hands', 'detail', 'lift', 'waist', 'standing', 'wrist', 'digits', 'nails', 'stance-roll'):
        labels = dict(torso='Поза стоя', print='Принт на футболке', bracelet='Браслет',
                      plaid='Рисунок брюк', cuff='Рукав', turn='Три четверти', back='Со спины',
                      full='В полный рост', night='Ночной свет', bay='Свет мастерской')
        captions = ('ДО     /     Меланж, стоя', 'ПОСЛЕ     /     Жёлтый комплект')
        if fit in ('detail', 'digits'):
            labels = dict(forearm='Локоть и кисть', palm='Правая кисть', other='Левая кисть',
                          lateral='Профиль руки')
        if fit in ('hands', 'detail'):
            captions = ('ДО     /     3947293', 'ПОСЛЕ     /     Предплечья и кисти')
        if fit == 'nails':
            labels = dict(right='Правая кисть с браслетом', left='Левая кисть', tips='Кончики пальцев',
                          thumb='Большой палец')
        if fit in ('wrist', 'digits', 'nails'):
            captions = ('ДО     /     9532ff4', 'ПОСЛЕ     /     Запястья и пальцы')
        if fit == 'stance-roll':
            labels = dict(torso='Руки и посадка футболки')
            captions = ('ДО     /     3947293', 'ПОСЛЕ     /     Предплечья, кисти и футболка')
        if fit == 'waist':
            labels = dict(waist='Посадка футболки', under='Пояс снизу',
                          flank='Боковой шов', crease='Кожа и складки')
        if fit in ('lift', 'waist'):
            captions = ('ДО     /     85e06e0', 'ПОСЛЕ     /     Подгиб и пояс')
        if fit == 'standing':
            labels = dict(torso='Руки и посадка футболки')
            captions = ('ДО     /     3947293', 'ПОСЛЕ     /     3bdcd1d')
    elif fit == 'crown':
        labels = dict(aligned='Дневной портрет', fringe='Пробор и чёлка', crown='Вид сверху',
                      side='У виска', angle='Три четверти', profile='Профиль', rear='Затылок',
                      low='Ракурс снизу', front='Анфас', full='В полный рост',
                      night='Ночной свет', bay='Свет мастерской')
        captions = ('ДО     /     a0ad9ab', 'ПОСЛЕ     /     Макушка и укладка волос')
    elif fit in ('profile-red', 'profile-grey'):
        labels = dict(front='Анфас', angle='Три четверти', profile='Профиль',
                      night='Ночной свет', bay='Свет мастерской')
        if fit == 'profile-red':
            labels.update(aligned='Дневной свет', binding='Подбородок и горловина',
                          low='Ракурс снизу', full='В полный рост')
            detail = 'Скулы, щёки и складка под подбородком'
        else:
            labels.update(portrait='Портрет сидя в очках', cheek='Щека крупным планом')
            detail = 'Контур щёк'
        captions = ('ДО     /     50a44a8', 'ПОСЛЕ     /     '+detail)
    elif fit == 'neck':
        labels = dict(aligned='Портрет при дневном свете', binding='Горловина и цепочка',
                      strap='Ремень у плеча', cotton='Складки трикотажа', low='Ракурс снизу',
                      front='Анфас', angle='Три четверти', profile='Профиль', back='Со спины',
                      full='В полный рост', night='Ночной свет', bay='Свет мастерской')
        captions = ('ДО     /     90001d1', 'ПОСЛЕ     /     Горловина, цепочка и складки')
    elif fit in ('portrait-red', 'portrait-grey'):
        labels = dict(front='Анфас', angle='Три четверти', mouth='Губы и усы')
        if fit == 'portrait-red':
            labels.update(aligned='Портрет при дневном свете', fringe='Пробор и чёлка',
                          chin='Форма бородки', low='Ракурс снизу', profile='Профиль',
                          full='В полный рост', night='Ночной свет', bay='Свет мастерской')
            caption = 'Пропорции лица, волосы и кожа'
        else:
            labels['portrait'] = 'Портрет в очках'
            labels['mouth'] = 'Губы и щетина'
            caption = 'Материал кожи и губ'
        captions = ('ДО     /     2f86843', 'ПОСЛЕ     /     '+caption)
    elif fit in ('eyes-red', 'eyes-grey'):
        if fit == 'eyes-grey':
            labels = dict(portrait='Портрет сидя', glasses='Очки крупным планом',
                          open='Та же камера без очков', angle='Три четверти')
        else:
            labels = dict(open='Веки, брови и радужки', oblique='Внешний угол глаза',
                          closed='Смыкание век', aligned='По линии глаз', front='Анфас',
                          angle='Три четверти', profile='Профиль', full='В полный рост',
                          day='Дневной свет', night='Ночной свет', bay='Свет мастерской')
        captions = ('ДО     /     9450606', 'ПОСЛЕ     /     Веки и взгляд')
    elif fit in ('jaw-red', 'jaw-grey'):
        labels = dict(portrait='Красная футболка' if fit == 'jaw-red' else 'Серая футболка и очки',
                      front='Анфас', angle='Три четверти', profile='Профиль',
                      cheek='Кожа и подбородок', crown='Волосы и виски', full='В полный рост',
                      day='Дневной свет', night='Ночной свет', bay='Свет мастерской')
        if fit == 'jaw-red':
            labels['aligned'] = 'Кадр по линии глаз'
        captions = ('ДО     /     54a07cb', 'ПОСЛЕ     /     Контур лица и кожа')
    elif fit == 'seated':
        labels = dict(room='У окна', front='Анфас', angle='Три четверти', profile='Профиль',
                      full='Общий вид', chest='Складки', seam='Плечо и рукав', lap='Руки и колени',
                      hands='Кисть и бедро', day='Дневной свет', night='Ночной свет', bay='Свет мастерской')
        captions = ('ДО     /     Стоя', 'ПОСЛЕ     /     Сидя')
    elif fit == 'melange':
        labels = dict(room='Портрет у окна', front='Анфас', angle='Три четверти', side='Профиль',
                      full='В полный рост', close='Щетина и очки', chest='Складки футболки',
                      seam='Пройма и плечо', day='Дневной свет', night='Ночной свет', bay='Свет мастерской')
        captions = ('ДО     /     08cc307', 'ПОСЛЕ     /     Серый меланж и щетина')
    elif fit == 'expression':
        labels = dict(front='Анфас', angle='Три четверти', side='Профиль', glasses='В очках',
                      full='В полный рост', open='Взгляд', closed='Смыкание век', goatee='Усы и бородка',
                      part='Пробор и макушка')
        captions = ('ДО     /     2f1e0d6', 'ПОСЛЕ     /     Веки, щёки и волосы')
    elif fit in ('sling-light', 'expression-light'):
        labels = dict(day='Дневной свет', night='Ночной свет', bay='Свет мастерской')
        captions = ('ДО     /     b513722', 'ПОСЛЕ     /     Одежда и аксессуары')
        if fit == 'expression-light':
            captions = ('ДО     /     2f1e0d6', 'ПОСЛЕ     /     Веки, щёки и волосы')
    elif fit == 'sling':
        labels = dict(portrait='Портрет', wear='Футболка и ремень', turn='Три четверти', full='В полный рост',
                      binding='Плетение и кромка', neck='Цепочка под воротом', back='Вид со спины',
                      pouch='Молния и швы')
        captions = ('ДО     /     b513722', 'ПОСЛЕ     /     Одежда и аксессуары')
    elif fit == 'lining':
        labels = dict(front='Анфас', mouth='Контур губ и щетина')
        captions = ('ДО     /     83a0230', 'ПОСЛЕ     /     Внутренняя поверхность рта')
    elif fit == 'contact':
        labels = dict(front='Анфас', angle='Три четверти', open='Уголки глаз', closed='Смыкание век',
                      mouth='Смыкание губ', earA='Мочка и щека · A', earB='Мочка и щека · Б')
        captions = ('ДО     /     1652dc4', 'ПОСЛЕ     /     Складки кожи')
    elif fit in ('face', 'light'):
        if fit == 'light':
            labels = dict(day='Дневной свет', night='Ночной свет', bay='Свет мастерской',
                          eyes='Веки и брови', beard='Усы и бородка')
        captions = ('ДО     /     b468549', 'ПОСЛЕ     /     Портрет')
    captures = [p.with_name(p.name+'Frames') for p in (left, right)]
    a, b = [verify(data, frames) for data, frames in zip((left, right), captures)]
    check(a['bake']['inputs'] == b['bake']['inputs'], 'source files')
    for k in ('samples', 'studio', 'seed', 'blender'):
        check(a['render'][k] == b['render'][k], k)
    out.mkdir(parents=True, exist_ok=True)
    comparison = dict(before=a, after=b, boards={})
    if fit == 'focus':
        check(a['bake'] == b['bake'], 'same portrait and maps')
        check(a['render']['views']['aligned']['pose_sha'] != b['render']['views']['aligned']['pose_sha'],
              'focus pose missing')
    if fit == 'seated':
        check(a['bake'] == b['bake'], 'same standing model and maps')
        check(a['render']['views']['room']['pose_sha'] != b['render']['views']['room']['pose_sha'],
              'seated pose missing')
        file = right/'runtime/kasper_seated.pose'
        comparison['pose'] = dict(file=file.name, sha256=digest(file), bytes=file.stat().st_size)
    if fit in ('jaw-grey', 'eyes-grey', 'portrait-grey', 'profile-grey'):
        for folder, info in zip((left, right), (a, b)):
            pose = folder/'runtime/kasper_seated.pose'
            info['seated'] = dict(sha256=digest(pose), bytes=pose.stat().st_size)
    for key, title in labels.items():
        va, vb = [r['render']['views'][key] for r in (a, b)]
        check(va['camera'] == vb['camera'] and va['glasses'] == vb['glasses'], key)
        if fit in ('light', 'sling-light', 'expression-light', 'melange', 'seated', 'jaw-red', 'jaw-grey',
                   'eyes-red', 'eyes-grey', 'focus', 'portrait-red', 'portrait-grey', 'neck', 'lids', 'eye-detail',
                   'profile-red', 'profile-grey', 'crown', 'ramen', 'hands', 'detail', 'lift', 'waist', 'standing',
                   'wrist', 'digits', 'nails', 'stance-roll'):
            check(va['lighting'] == vb['lighting'], key+' lamps')
        w, h = va['camera'][-2:]
        board = Image.new('RGB', (2*w+48, h+172), '#10171f')
        draw = ImageDraw.Draw(board)
        draw.text((20, 14), 'Каспер   /   '+title, font=font(30, True), fill='#f3f5f7')
        draw.text((board.width-20, 25), 'ПОСАДКА   35     /     ПЕРСОНАЖИ', anchor='rt',
                  font=font(15, True), fill='#a2b1bd')
        for i, label in enumerate(captions):
            x = 20+i*(w+8)
            color = ('#c8d1d9', '#86e7c2')[i]
            draw.rectangle((x, 68, x+3, 88), fill=color)
            draw.text((x+14, 66), label, font=font(17, True), fill=color)
            with Image.open(captures[i]/(key+'.png')) as im:
                check(im.size == (w, h), key)
                board.paste(im, (x, 104))
        line = 'Blender '+a['render']['blender']+' Cycles    /    P35H и поза из C++    /    Одинаковые камеры и свет    /    Вне UE'
        draw.text((20, h+126), line, font=font(17), fill='#b5c3ce')
        dest = out/(key+'.jpg')
        board.save(dest, quality=95, subsampling=0, optimize=True)
        comparison['boards'][key] = digest(dest)
    (out/'Pairs.json').write_text(json.dumps(comparison, indent=2)+'\n')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for k in ('left', 'right', 'out'):
        parser.add_argument(k, type=Path)
    parser.add_argument('--fit', choices=['lower', 'upper', 'arms', 'summary', 'face', 'light', 'contact', 'lining', 'sling',
                                          'sling-light', 'expression', 'expression-light', 'melange', 'seated', 'jaw-red', 'jaw-grey',
                                          'eyes-red', 'eyes-grey', 'focus', 'portrait-red', 'portrait-grey', 'neck', 'lids',
                                          'profile-red', 'profile-grey', 'crown', 'ramen', 'hands', 'detail', 'lift', 'waist', 'standing',
                                          'wrist', 'digits', 'nails', 'stance-roll'])
    report(**vars(parser.parse_args()))
