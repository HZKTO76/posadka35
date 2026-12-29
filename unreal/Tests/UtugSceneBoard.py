"""Compare CarryView.py renders of the same C++ lift, joined to the portrait records."""
import argparse
import json
from pathlib import Path

from PIL import Image, ImageDraw

from PortraitBoard import check, digest, font


def compare(before, after, out):
    portraits = json.loads((out/'Pairs.json').read_text())
    sources = [before, after]
    records = [json.loads((folder/'cameras.json').read_text()) for folder in sources]
    common = {key: records[0][key] for key in ('engine', 'blender', 'seed', 'samples',
                                               'scale', 'lights', 'views', 'stage')}
    check(common['engine'] == 'CYCLES' and common['scale'] == 100, 'renderer')
    check(all(records[1][key] == value for key, value in common.items()), 'camera or light change')
    check(set(common['views']) == {'faces', 'cinema'}, 'expected lift cameras')
    for i, record in enumerate(records):
        check(record['rigs']['utug'] == portraits['rig'][i], 'witness rig')
        for name, sha in portraits['maps'][i].items():
            check(record['maps']['utug/'+name] == sha, name)
    check(records[0]['rigs']['kasper'] == records[1]['rigs']['kasper'], 'Kasper rig')
    check(records[0]['poses']['after-kasper.bin'] == records[1]['poses']['after-kasper.bin'], 'Kasper pose')
    check(records[0]['poses']['after-utug.bin'] != records[1]['poses']['after-utug.bin'], 'witness pose')
    for name, sha in records[0]['maps'].items():
        if name.startswith('kasper/'):
            check(records[1]['maps'][name] == sha, name)
    result = dict(**common, inputs=[{k: rec[k] for k in ('rigs', 'maps', 'poses', 'frames')}
                                    for rec in records], boards={})
    for name, title in [('faces', 'Крупный план'), ('cinema', 'Подъём')]:
        lens, w, h = common['views'][name][-3:]
        shot = 'after-'+name+'.png'
        board = Image.new('RGB', (w+40, 2*h+206), '#10171f')
        pen = ImageDraw.Draw(board)
        pen.text((20, 14), 'Утюг и Каспер   /   '+title, font=font(31, True), fill='#f4f6f5')
        pen.text((w+20, 24), 'ПОСАДКА 35    /    СВАДЬБА', font=font(18, True), fill='#a8b7c2', anchor='rt')
        for i, (label, ink) in enumerate([('До', '#c8d1d9'), ('После', '#86e7c2')]):
            path = sources[i]/shot
            check(records[i]['frames'][shot] == digest(path), shot)
            y = 66+i*(h+48)
            pen.rectangle((20, y, 23, y+22), fill=ink)
            pen.text((34, y-2), label, font=font(20, True), fill=ink)
            with Image.open(path) as frame:
                check(frame.size == (w, h), 'resolution')
                board.paste(frame, (20, y+32))
        pen.text((20, 2*h+164), f"Blender {common['blender']} Cycles    /    P35H и позы из C++"
                 f"    /    {lens} мм    /    Одинаковые камера и свет    /    Вне UE",
                 font=font(19), fill='#b5c3ce')
        dest = out/(name+'.jpg')
        board.save(dest, quality=95, subsampling=0, optimize=True)
        result['boards'][dest.name] = digest(dest)
    (out/'Scene.json').write_text(json.dumps(result, indent=2)+'\n')


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('before', 'after', 'out'):
        cli.add_argument(key, type=Path)
    args = cli.parse_args()
    compare(args.before, args.after, args.out)
