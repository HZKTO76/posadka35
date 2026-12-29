"""Compare only matched C++ pose previews. Inputs are two PortraitPreview directories."""
import argparse
from hashlib import sha256
import json
from pathlib import Path

from PIL import Image,ImageDraw,ImageFont

LABELS={'fold':'У крыла носа', 'other':'С обратной стороны', 'open':'Ресницы', 'closed':'Смыкание век',
        'front':'Анфас', 'angle':'Три четверти', 'side':'Профиль', 'driver':'За рулём', 'full':'В полный рост',
        'temple':'Висок', 'fringe':'Линия роста волос'}
SECTIONS={'witness':('Свадьба',''), 'duo':('Два ключа',''), 'face':('Лицо','Полость рта, веки и ресницы'), 'hair':('Волосы','Виски, чёлка и макушка')}


def check(ok,label):
    if not ok:
        raise ValueError('Comparison mismatch: '+label)


def font(size,bold=False):
    return ImageFont.truetype('DejaVuSans'+('-Bold' if bold else '')+'.ttf',size)


def digest(path):
    return sha256(path.read_bytes()).hexdigest()


def compare(left,right,out,stage):
    states=[left,right]
    records=[json.loads((p/'cameras.json').read_text()) for p in states]
    views=[record.pop('views') for record in records]
    rigs=[record.pop('rig') for record in records]
    separate=stage in ('duo','witness')
    if separate:
        maps=[record.pop('maps') for record in records]
        for folder,atlas in zip(states,maps):
            check(set(atlas)=={'body.png','body_n.png','face.png','face_n.png','face_r.png'},'atlas')
            for key,value in atlas.items():
                check(digest(folder/'hero'/key)==value,key)
        check(maps[0]['face.png']!=maps[1]['face.png'],'identical faces')
        check(maps[0]['body.png']!=maps[1]['body.png'],'identical outfits')
    if stage=='witness':
        views=[{k:v[k] for k in ('front','angle','side')} for v in views]
    check(records[0]==records[1],'lighting, renderer, motion or materials')
    check(rigs[0]!=rigs[1],'identical rigs')
    check(views[0].keys()==views[1].keys() and views[0],'view names')
    pairs=dict(**records[0],rig=rigs,views={})
    if separate:
        pairs['maps']=maps
    out.mkdir(parents=True,exist_ok=True)
    for name in views[0]:
        rows=[v[name] for v in views]
        pose=[row.pop('pose_sha') for row in rows]
        image=[row.pop('image_sha') for row in rows]
        check(rows[0]==rows[1],name)
        params=rows[0]
        w,h=params['width'],params['height']
        board=Image.new('RGB',(2*w+48,h+165),'#10171f')
        draw=ImageDraw.Draw(board)
        title,edit=SECTIONS[stage]
        if stage=='witness':
            labels=['До    /    На основе Царёва','После    /    Утюг из миссии с Каспером']
            prefix='Утюг   /   '
        elif stage=='duo':
            labels=['Царёв','Утюг']
            prefix=''
        else:
            labels=['ДО     /     Исходная сетка','ПОСЛЕ     /     '+edit]
            prefix='Царёв   /   '
        draw.text((20,15),prefix+LABELS[name],font=font(30,True),fill='#f4f6f5')
        draw.text((board.width-20,25),'ПОСАДКА   35     /     '+title.upper(),font=font(15,True),
                  fill='#9daebb',anchor='rt')
        for i,(state,label,color) in enumerate(zip(states,labels,
                                                    ['#c8d1d9','#86e7c2'])):
            p=state/(name+'.png')
            check(image[i]==digest(p),str(p))
            with Image.open(p) as im:
                check(im.size==(w,h),name)
                x=20+(w+8)*i
                draw.rectangle((x,68,x+3,88),fill=color)
                draw.text((x+14,67),label,font=font(17,True),fill=color)
                board.paste(im,(x,104))
        draw.text((20,h+123),'Blender '+pairs['blender']+' Cycles    /    Сетка P35H и поза из C++    /    Одинаковые камеры и свет    /    Вне UE',
                  font=font(17),fill='#b5c3ce')
        dest=out/(name+'.jpg')
        board.save(dest,quality=95,subsampling=0,optimize=True)
        pairs['views'][name]=dict(**params,pose_sha=pose,image_sha=image,board_sha=digest(dest))
    (out/'Pairs.json').write_text(json.dumps(pairs,indent=2)+'\n')


if __name__=='__main__':
    c=argparse.ArgumentParser(description=__doc__)
    for k in ('left','right','out'):c.add_argument(k,type=Path)
    c.add_argument('stage',choices=SECTIONS)
    compare(**vars(c.parse_args()))
