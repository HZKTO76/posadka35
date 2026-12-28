"""Pair the six road views from CanopyPreview.py. Python 3, Pillow, DejaVu Sans.
From unreal/ run python3 -B Tests/CanopyBoard.py Saved/North/TreeRenders
"""
import argparse
from hashlib import sha256
import json
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

VIEWS = {'approach':'01    Дорога 151 к узлу 205    /    Ель у ограды',
         'outbound':'02    От узла 206 к узлу 207    /    Ели по обе стороны дороги 229',
         'inbound':'03    От узла 207 к узлу 206    /    Встречная полоса у поворота'}


def panel(directory):
    setup=json.loads((directory/'manifest.json').read_bytes())
    if list(setup['views'])!=list(VIEWS) or len(setup['trees'])!=3 or setup['mi62_clip']!=.33:
        raise ValueError('expected three camera pairs and MI62 mask')
    width=setup['width']
    height=round(9*width/16)
    if width<780:
        raise ValueError('use a full-size render')
    total=2*width+68
    board=Image.new('RGB',(total,3*height+369),'#101c28')
    pen=ImageDraw.Draw(board)
    def label(x,y,text,size,color='#ecf1f5',bold=False,anchor='lm'):
        font=ImageFont.truetype('DejaVuSans'+('-Bold' if bold else '')+'.ttf',size)
        pen.text((x,y),text,font=font,fill=color,anchor=anchor)
    label(26,45,'Харовск    /    Молодёжная улица',38,bold=True)
    label(total-26,45,'Blender Cycles    ·    Вне Unreal Engine',27,'#bdd0de',True,'rm')
    label(26,105,'ДО     /     Кроны над полосами',27,'#ffca98',True)
    label(42+width,105,'ПОСЛЕ     /     Перенос трёх елей',27,'#8ce8ca',True)
    hashes={}
    for i,(name,caption) in enumerate(VIEWS.items()):
        y=137+i*(height+58)
        for col,key in enumerate(('Before','After')):
            path=directory/f'{key}_{name}.jpg'
            hashes[path.name]=sha256(path.read_bytes()).hexdigest()
            with Image.open(path) as pic:
                if pic.size!=(width,height):
                    raise ValueError(f'wrong resolution {path}')
                board.paste(pic,(26+col*(width+16),y))
        label(26,y+height+25,caption,23,'#c4d3de')
    label(26,board.height-32,'P35M    /    Исходная маска ветвей MI62    /    Одинаковые камеры и свет',22,'#abc0d1')
    label(total-26,board.height-32,'© Участники OpenStreetMap    ·    ODbL 1.0',22,'#abc0d1',False,'rm')
    path=directory/'Canopy.jpg'
    board.save(path,quality=93,subsampling=0)
    hashes[path.name]=sha256(path.read_bytes()).hexdigest()
    if len(set(hashes.values()))!=7:
        raise ValueError('duplicate frame')
    setup['output_sha256']=hashes
    (directory/'Pairs.json').write_text(json.dumps(setup,indent=2,ensure_ascii=False)+'\n',encoding='utf-8')
    print(setup['source'],setup['triangles'],'triangles',width,height,setup['samples'],'samples',path)


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('directory',type=Path)
    panel(cli.parse_args().directory)
