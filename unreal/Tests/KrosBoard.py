"""Reproduce the two still comparisons. See Docs/Handoff/KrosScene.md."""
import argparse
import csv
import json
from pathlib import Path


def render(data, pair):
    from CarryWalkView import WALK, CarryView
    CarryView.VIEWS.update(walk=WALK)
    CarryView.render(argparse.Namespace(data=data, poses=pair, out=pair, states=['hit', 'miss'],
                                       views=['walk'], samples=22, scale=100))


def boards(pair, acting, faces, out):
    from PIL import Image, ImageDraw
    from PortraitBoard import check, font, digest
    out.mkdir(parents=True, exist_ok=True)
    meta = []
    dark, mint, white, dim = '#101821', '#7bf1d0', '#f3f6fa', '#b8c9d8'

    def read(folder, poses, name):
        info = json.loads((folder/'cameras.json').read_text())
        check(info['engine'] == 'CYCLES' and info['scale'] == 100, 'Cycles')
        for path, value in info['poses'].items():
            check(digest(poses/path) == value, path)
        check(digest(folder/name) == info['frames'][name], name)
        meta.append(info)
        return Image.open(folder/name).convert('RGB')

    def label(x, y, text, size, shade=white, bold=True):
        draw.text((x,y),text,font=font(size,bold),fill=shade,anchor='lm')

    with (pair/'beats.csv').open(encoding='utf-8', newline='') as stream:
        beats = list(csv.reader(stream))
    check([row[:3] for row in beats] == [['hit','4','4'],['miss','4','3.45']], 'times')
    sheet = Image.new('RGB', (1456, 920), dark)
    draw = ImageDraw.Draw(sheet)
    label(21,38,'Два ключа    /    Шаг Утюга',32)
    label(935,38,'4,00 с     /     Одна камера, два исхода',22,dim,False)
    for i, (key, _, _, line) in enumerate(beats):
        x = 18+i*714
        label(x,94,('E в ритм    ·    Опора', 'Пропуск сигнала    ·    Перенос веса')[i],24,mint)
        frame = read(pair,pair,key+'-walk.png')
        sheet.paste(frame.resize((704,704),Image.Resampling.LANCZOS),(x,122))
        label(x+7,851,line,22)
    label(24,895,'Blender 4.3 Cycles    /    Поза P35H и ввод из C++    /    Студийный свет вне UE',19,dim,False)
    sheet.save(out/'Step.jpg',quality=94,subsampling=0)
    sheet = Image.new('RGB', (1456, 628), dark)
    draw = ImageDraw.Draw(sheet)
    label(21,38,'Два ключа    /    Ответ Утюга',32)
    label(939,38,'8,96 с     /     Одна камера, один свет',22,dim,False)
    for i, key in enumerate(['before','after']):
        x = 18+i*714
        frame = read(faces/key,acting/key,'after-faces.png')
        check(frame.size == (1434,600),'two-shot')
        label(x,94,('До    /    Исходный взгляд', 'После    /    Взгляд и улыбка')[i],24,mint)
        # Same two unscaled 350 x 460 face crops from each full 2.39:1 frame.
        for j, centre in enumerate([311,1110]):
            sheet.paste(frame.crop((centre-175,55,centre+175,515)),(x+354*j,122))
    for field in ['blender','rigs','maps','seed','lights']:
        check(all(m[field] == meta[0][field] for m in meta),field)
    for field in ['views','samples','stage']:
        check(meta[2][field] == meta[3][field],field)
    label(24,605,'Blender 4.3 Cycles    /    Фрагменты одного плана P35H на каждую версию    /    Вне UE',19,dim,False)
    sheet.save(out/'Glance.jpg',quality=95,subsampling=0)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    run = cli.add_subparsers(dest='action',required=True)
    images = run.add_parser('render')
    images.add_argument('data',type=Path)
    images.add_argument('pair',type=Path)
    compose = run.add_parser('compare')
    for key in ['pair','acting','faces','out']:
        compose.add_argument(key,type=Path)
    options = cli.parse_args()
    if options.action == 'render':
        render(options.data, options.pair)
    else:
        boards(options.pair, options.acting, options.faces, options.out)
