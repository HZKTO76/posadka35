"""Compare StationPreview --id steel-a / steel-b. Run from unreal/ with Pillow."""
import hashlib
import json
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path('Saved/StationVisual')
OUT = ROOT/'Grilles'


def render():
    OUT.mkdir(exist_ok=True)
    folders = [ROOT/name for name in ('steel-a','steel-b')]
    left,right = [json.loads((d/'manifest.json').read_bytes()) for d in folders]
    for k in left.keys() | right.keys():
        if k not in ('meshes','triangles') and left[k]!=right[k]:
            raise ValueError(('render changed',k))
    changed = {k for k in left['meshes'] if left['meshes'][k]!=right['meshes'][k]}
    if (left['meshes'].keys()!=right['meshes'].keys() or changed!={'detail_39'}
            or right['triangles']-left['triangles']!=3120):
        raise ValueError('expected only the five grilles')
    data = {k:v for k,v in left.items() if k!='meshes'}
    data.update(before=left['meshes']['detail_39'], after=right['meshes']['detail_39'],
                triangles_after=right['triangles'])
    w = left['width']
    for key,desc in [('grille','Окно W4 в группе из трёх'),
                     ('wing','Правое крыло  ·  W10 и W11'),
                     ('facade','Общий вид  ·  камера по снимку 2013 года')]:
        h = left['views'][key].get('height',round(w*9/16))
        panel = Image.new('RGB',(w*2+78,h+218),'#101920')
        draw = ImageDraw.Draw(panel)

        def text(x,y,title,size,color='#e1ebed',bold=False,anchor='lm'):
            font = ImageFont.truetype('DejaVuSans'+('-Bold' if bold else '')+'.ttf',size)
            draw.text((x,y),title,font=font,fill=color,anchor=anchor)
        text(28,44,'Станция Харовская  /  Фасад со стороны путей',35,bold=True)
        text(panel.width-28,44,desc,29,'#97d3d4',anchor='rm')
        draw.line((28,85,panel.width-28,85),fill='#324f60',width=2)
        for i,(folder,label) in enumerate(zip(folders,['ДО    /    Платформа и исходные окна',
                                                        'ПОСЛЕ    /    Стальные решётки в пяти проёмах'])):
            image = Image.open(folder/(key+'.png')).convert('RGB')
            if image.size!=(w,h):
                raise ValueError('inconsistent size')
            digest = hashlib.sha256(image.tobytes()).hexdigest()
            control = data['views'][key]
            if digest==control.get('before_rgb'):
                raise ValueError('no visible change')
            control[('before_rgb','after_rgb')[i]] = digest
            x = 28+i*(w+22)
            text(x,127,label,27,('#ffc688','#85e1cd')[i],True)
            panel.paste(image,(x,162))
        text(28,h+191,'Blender 4.3.2 Cycles   /   P35M из проекта   /   Одинаковые камеры и свет   /   Вне UE',22)
        text(panel.width-28,h+191,'© Участники OpenStreetMap  ·  ODbL 1.0',21,'#afc1d6',anchor='rm')
        panel.save(OUT/(key+'.jpg'),quality=94,subsampling=0)
    (OUT/'Pairs.json').write_text(json.dumps(data,indent=2,ensure_ascii=False)+'\n',encoding='utf-8')


if __name__=='__main__':
    render()
