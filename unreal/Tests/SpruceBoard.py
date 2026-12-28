"""Pair the two spruce passes rendered from the same anchors and camera setup.
From unreal/ after the north road and porch exports. See also CanopyPreview.py.

for mode in Before After; do
    blender -b --factory-startup -t 4 --python-exit-code 1 -P Tests/CanopyPreview.py -- \
        --after Saved/North/Canopy/After.txt --spruce "$mode" --spruce-meshes Saved/Spruce/Near \
        --porches Saved/North/Porches/After --width 928 --samples 32 --out Saved/Spruce/Views
done
for level in Mid Far; do
    blender -b --factory-startup -t 4 --python-exit-code 1 -P Tests/CanopyPreview.py -- \
        --after Saved/North/Canopy/After.txt --spruce After --spruce-meshes "Saved/Spruce/$level" \
        --porches Saved/North/Porches/After --width 928 --samples 32 --stand-only --out "Saved/Spruce/Views/$level"
done
python3 -B Tests/SpruceBoard.py Saved/Spruce/Views --levels

© OpenStreetMap contributors, ODbL 1.0.
"""
import argparse
from hashlib import sha256
import json
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont


VIEWS = {
    'stand':'Изгиб Молодёжной    /    Силуэты крон над обочиной',
    'stem':'Под кроной    /    Кора и основания ветвей    /    Заполняющий свет 24 Вт',
    'approach':'К узлу 205    /    Вид у дома с голубым фасадом',
    'inbound':'От узла 207 к узлу 206    /    Встречная полоса у поворота'
}
SPRUCE = ('nature_8','nature_9','nature_10')
STAGES = ('Before','After')


def verify(directory):
    a,b = [json.loads((directory/('manifest_'+s+'.json')).read_bytes()) for s in STAGES]
    if (a['spruce'],b['spruce'])!=STAGES or set(a['views'])!=set(VIEWS):
        raise ValueError('incorrect passes or camera names')
    fixed = {k:v for k,v in a.items() if k not in ('spruce','triangles','meshes')}
    if fixed!={k:v for k,v in b.items() if k not in ('spruce','triangles','meshes')}:
        raise ValueError('lighting, views or scene selection changed')
    if len(a['trees'])!=3 or any(t['before']!=t['after'] for t in a['trees'].values()):
        raise ValueError('moved root')
    A,B = a['meshes'],b['meshes']
    if A.keys()!=B.keys() or any(A[k]!=B[k] for k in A if k not in SPRUCE):
        raise ValueError('non-spruce geometry changed')
    for key in SPRUCE:
        if A[key]['sha256']==B[key]['sha256'] or A[key]['instances']!=B[key]['instances']:
            raise ValueError('check the spruce export and instance counts for '+key)
    fixed['unchanged']={k:v for k,v in A.items() if k not in SPRUCE}
    for stage,data in zip(STAGES,(a,b)):
        fixed[stage]={'triangles':data['triangles'], 'spruces':{k:data['meshes'][k] for k in SPRUCE}}
    return fixed


def board(directory,setup,hashes,filename,names):
    width=setup['width']
    height=round(9*width/16)
    if width<800:
        raise ValueError('use a full-size render')
    total=2*width+80
    panel=Image.new('RGB',(total,2*height+347),'#111d28')
    pen=ImageDraw.Draw(panel)
    def label(x,y,text,size,color='#edf4f9',bold=False,anchor='lm'):
        face=ImageFont.truetype('DejaVuSans'+('-Bold' if bold else '')+'.ttf',size)
        pen.text((x,y),text,font=face,fill=color,anchor=anchor)

    label(30,50,'Харовск    /    Ели на Молодёжной',38,bold=True)
    label(total-30,50,'Blender Cycles    ·    Вне Unreal Engine',26,'#c0d2df',True,'rm')
    pen.line([(30,88),(total-30,88)],fill='#365164',width=2)
    label(30,122,'ДО      /      Исходные модели',25,'#ffc694',True)
    label(50+width,122,'ПОСЛЕ      /      Детализация елей, LOD 0',25,'#8ce3cb',True)
    for row,name in enumerate(names):
        y=158+row*(height+66)
        for col,key in enumerate(STAGES):
            path=directory/f'{key}_{name}.jpg'
            hashes[path.name]=sha256(path.read_bytes()).hexdigest()
            with Image.open(path) as pic:
                if pic.size!=(width,height):
                    raise ValueError(f'wrong resolution {path}')
                panel.paste(pic,(30+col*(width+20),y))
        label(30,y+height+29,'0'+str(list(VIEWS).index(name)+1),23,'#8ce3cb',True)
        label(87,y+height+29,VIEWS[name],23,'#d5e6ef')
        if hashes[f'Before_{name}.jpg']==hashes[f'After_{name}.jpg']:
            raise ValueError('identical images in '+name)
    pen.line([(30,panel.height-56),(total-30,panel.height-56)],fill='#365164',width=2)
    label(30,panel.height-29,'P35M    ·    Одинаковые камеры, освещение и позиции деревьев',21,'#a9bfd0')
    label(total-30,panel.height-29,'© Участники OpenStreetMap    ·    ODbL 1.0',21,'#a9bfd0',False,'rm')
    dest=directory/filename
    panel.save(dest,quality=94,subsampling=0)
    hashes[filename]=sha256(dest.read_bytes()).hexdigest()
    print(dest,panel.size)


def detail_levels(directory,setup,hashes):
    """Same 1:1 crop of the road bend, each exported LOD forced in Cycles."""
    w,h=setup['width'],round(setup['width']*9/16)
    left,span=round(w*.116),round(w*.634)
    total=3*span+100
    panel=Image.new('RGB',(total,h+220),'#111d28')
    pen=ImageDraw.Draw(panel)
    def label(x,y,text,size,color='#edf4f9',bold=False,anchor='lm'):
        face=ImageFont.truetype('DejaVuSans'+('-Bold' if bold else '')+'.ttf',size)
        pen.text((x,y),text,font=face,fill=color,anchor=anchor)
    label(30,44,'Харовск    /    Три уровня детализации',35,bold=True)
    label(total-30,44,'Blender Cycles    ·    Вне Unreal Engine',25,'#c0d2df',True,'rm')
    pen.line([(30,83),(total-30,83)],fill='#365164',width=2)
    for i,(name,caption) in enumerate((('','Ближний'),('Mid','Средний'),('Far','Дальний'))):
        root=directory/name
        data=json.loads((root/'manifest_After.json').read_bytes())
        for k in ('origin_m','basis','sky','sun','sun_strength','ev','width','mi62_clip','samples',
                  'trees','seed','source','tree_limit_m','normal_source','color_transform'):
            if data[k]!=setup[k]:
                raise ValueError('setup differs for '+k)
        if data['views']['stand']!=setup['views']['stand']:
            raise ValueError('camera')
        if {k:v for k,v in data['meshes'].items() if k not in SPRUCE}!=setup['unchanged']:
            raise ValueError('context changed')
        if any(data['meshes'][k]['instances']!=setup['After']['spruces'][k]['instances'] for k in SPRUCE):
            raise ValueError('instance count')
        source=root/'After_stand.jpg'
        hashes[source.relative_to(directory).as_posix()]=sha256(source.read_bytes()).hexdigest()
        x=30+i*(span+20)
        label(x,122,f'LOD {i}     /     {caption} план',24,'#8ce3cb',True)
        with Image.open(source) as pic:
            if pic.size!=(w,h):
                raise ValueError('resolution')
            panel.paste(pic.crop((left,0,left+span,h)),(x,152))
        if i:
            setup[name]={'triangles':data['triangles'],'spruces':{k:data['meshes'][k] for k in SPRUCE}}
    if len({hashes[key] for key in ('After_stand.jpg','Mid/After_stand.jpg','Far/After_stand.jpg')})!=3:
        raise ValueError('duplicate LOD renders')
    label(30,h+185,'P35M    ·    Фиксированный LOD для всех елей    ·    Одна камера, одинаковый фрагмент кадра',21,'#a9bfd0')
    label(total-30,h+185,'© Участники OpenStreetMap    ·    ODbL 1.0',21,'#a9bfd0',False,'rm')
    dest=directory/'Levels.jpg'
    panel.save(dest,quality=94,subsampling=0)
    hashes[dest.name]=sha256(dest.read_bytes()).hexdigest()
    setup['level_crop_px']=[left,0,left+span,h]
    print(dest,panel.size)


def main(directory,levels):
    setup=verify(directory)
    hashes={}
    board(directory,setup,hashes,'Spruce.jpg',('stand','stem'))
    board(directory,setup,hashes,'Street.jpg',('approach','inbound'))
    if levels:
        detail_levels(directory,setup,hashes)
    setup['output_sha256']=hashes
    (directory/'Pairs.json').write_text(json.dumps(setup,indent=2,ensure_ascii=False)+'\n',encoding='utf-8')
    print(setup['source'],[setup[k]['triangles'] for k in STAGES],setup['samples'],'samples')


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('directory',type=Path)
    cli.add_argument('--levels',action='store_true')
    main(**vars(cli.parse_args()))
