"""HD dry Cycles views. Run with the 1024x576 --stadium-close After directory."""
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
from hashlib import sha256
import json,sys
d=Path(sys.argv[1]);m=json.loads((d/'manifest.json').read_bytes())
labels={'weld':'01    Узел перекладины    /    Круглая труба и сварной шов',
        'line':'02    В центре поля    /    Трава, грунт и следы краски'}
if m['width']!=1024 or tuple(m['views'])!=tuple(labels) or m['comparison']!='After':
    raise ValueError('expected 1024px close views')
im=Image.new('RGB',(1088,1390),'#111d28')
draw=ImageDraw.Draw(im)
def label(x,y,text,size,bold=False,fill='#eff6fb'):
    f=ImageFont.truetype('DejaVuSans'+('-Bold' if bold else '')+'.ttf',size)
    draw.text((x,y),text,font=f,fill=fill)
label(32,21,'Харовск    /    Детали футбольного поля',30,True)
label(32,65,'Blender Cycles 4.3.2    ·    Статическое приближение без UE, BC-сжатия и ветра',20,True,'#accadc')
for i,(key,caption) in enumerate(labels.items()):
    file=d/('After_'+key+'.jpg')
    frame=Image.open(file)
    if frame.size!=(1024,576) or m['views'][key]['samples']!=72:raise ValueError(file)
    y=110+628*i
    im.paste(frame,(32,y))
    label(32,y+586,caption,22,False,'#dfebf4')
    print(file,sha256(file.read_bytes()).hexdigest())
label(32,1352,'P35M   /   1024 × 576   /   72 spp     ·     © Участники OpenStreetMap   ·   ODbL 1.0',19,False,'#accadc')
im.save(d.parent/'Close.jpg',quality=96,subsampling=0)
