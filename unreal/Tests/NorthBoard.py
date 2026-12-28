"""Pair the four --north views after rendering north-before and north-final.
python -B Tests/NorthBoard.py Saved/North Saved/North/Boards
"""
import argparse
import csv
from hashlib import sha256
import json
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path('Saved/StationVisual')
VIEWS = {'sweep':'01    Вид на разрыв с севера', 'driving_bend':'02    Въезд с дороги 151',
         'shed':'03    Внутренняя кромка у сарая', 'bend':'04    Подъезд с дороги 229'}


def check(ok, tag):
    if not ok:
        raise ValueError(tag)


def digest(file):
    return sha256(file.read_bytes()).hexdigest()


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('data',type=Path)
    cli.add_argument('out',type=Path)
    args = cli.parse_args()
    args.out.mkdir(exist_ok=True,parents=True)
    dirs = (ROOT/'north-before',ROOT/'north-final')
    a,b = [json.loads((d/'manifest.json').read_bytes()) for d in dirs]
    old,new = (m.pop('meshes') for m in (a,b))
    counts = [m.pop('triangles') for m in (a,b)]
    check(a==b and list(a['views'])==list(VIEWS),'camera, light or render drift')
    edits = dict(city_96=1968,detail_96=-512)
    instances = {}
    with (args.data/'Plants.csv').open(encoding='utf-8') as stream:
        for row in csv.DictReader(stream):
            if row['skip']=='1':
                key = row['mesh']
                edits[key] = edits.get(key,0)-int(row['triangles'])
                instances[key] = instances.get(key,0)-1
    check(counts[1]-counts[0]==sum(edits.values())==-5233,'triangle budget')
    for key in sorted(old.keys()|new.keys()|edits.keys()):
        x = old[key]
        y = new.get(key,dict(instances=0,triangles=0,sha256=x['sha256']))
        check(y['instances']-x['instances']==instances.get(key,0),key)
        check(y['triangles']-x['triangles']==edits.get(key,0),key)
        if key in ('city_96','detail_96'):
            for mode,m in (('Before',x),('After',y)):
                check(digest(args.data/mode/(key+'.p35'))==m['sha256'],key)
        else:
            check(x['sha256']==y['sha256'],key)
    w,h = a['width'],round(a['width']*9/16)
    font = lambda n:ImageFont.truetype('DejaVuSans.ttf',n)
    bold = lambda n:ImageFont.truetype('DejaVuSans-Bold.ttf',n)
    pages = {}
    for section,name in enumerate(('Road','Verge')):
        board = Image.new('RGB',(2*w+64,2*h+290),'#101b24')
        p = ImageDraw.Draw(board)
        p.text((24,19),'Харовск    /    Молодёжная улица                                  D1     ·     205 – 206',font=bold(33),fill='#f4f8ff')
        p.text((24,78),'ДО     /     Два окончания дороги',font=bold(25),fill='#ffc887')
        p.text((w+40,78),'ПОСЛЕ     /     Сквозной проезд',font=bold(25),fill='#84e7ca')
        for row,key in enumerate(list(VIEWS)[section*2:section*2+2]):
            y = 116+(h+49)*row
            for column,d in enumerate(dirs):
                with Image.open(d/(key+'.png')) as image:
                    check(image.size==(w,h),key)
                    board.paste(image,(24+column*(w+16),y))
            p.text((24,y+h+8),VIEWS[key],font=font(23),fill='#c9d3df')
        p.text((24,2*h+231),a['source']+'    /    Blender, не Unreal    ·    Одинаковые камеры и свет    ·    © участники OpenStreetMap, ODbL 1.0',font=font(22),fill='#a8bbcd')
        file = args.out/(name+'.jpg')
        board.save(file,quality=94,subsampling=0)
        pages[file.name] = digest(file)
    info = dict(setup=a,triangles=counts,delta=edits,pages=pages)
    for k,d,m in zip(('before','after'),dirs,(old,new)):
        info[k] = dict(meshes=m,frames={v:digest(d/(v+'.png')) for v in VIEWS})
    (args.out/'Pairs.json').write_text(json.dumps(info,indent=2,ensure_ascii=False)+'\n',encoding='utf-8')
    print(counts,edits)


if __name__=='__main__':
    main()
