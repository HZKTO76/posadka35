from PIL import Image,ImageFont,ImageDraw
from pathlib import Path
import json,hashlib
root=Path("Saved/StationVisual")
w,h,p,g=864,486,26,18
ink='#f7f6ef';mute='#a9bdce';cold='#8bdcca';gold='#ffbc81'
report={}
for j,(header,detail,views,dest) in enumerate([
 ('Харовская   /   Продольный уклон','150 м перрона   •   шаг профиля 3 м',[('grade','Грунт закрывает край у южного торца','Покрытие выступает над балластом'),('platform','Прежняя горизонтальная плита','Кромка в 20 см над рельсами по проекту')],'Grade'),
 ('Харовская   /   Вид с путей','B3   •   Харовск',[('front','Кромка уходит под балласт','Уровень плиты следует профилю пути'),('track','Плоская плита и стойки','Сдвинуты плита, разметка и фонари')],'Station')]):
 canvas=Image.new('RGB',(2*w+2*p+g,2*h+267),'#101920')
 draw=ImageDraw.Draw(canvas)
 def label(x,y,t,s=23,c=ink,b=False,anchor='lm'):
    font=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans'+('-Bold' if b else '')+'.ttf',s)
    draw.text((x,y),t,font=font,fill=c,anchor=anchor)
 label(p,40,header,32,ink,True)
 label(canvas.width-p,40,detail,21,cold,False,'rm')
 draw.line((p,78,canvas.width-p,78),fill='#2d4857')
 for i,(name,old,new) in enumerate(views):
    for k,(side,note) in enumerate([('Before',old),('After',new)]):
        folder=root/(side+str(w));src=folder/(name+'.png')
        r=json.loads((folder/'manifest.json').read_bytes())
        controls={key:value for key,value in r.items() if key not in ('triangles','meshes')}
        a=report.setdefault(name,{})
        im=Image.open(src).convert('RGB')
        a[side]={'total':r['triangles'],'rgb_sha256':hashlib.sha256(im.tobytes()).hexdigest()}
        if not k:
            a['camera']=r['views'][name];test=controls;before=r
        else:
            assert test==controls and a['Before']['rgb_sha256']!=a['After']['rgb_sha256']
            assert r['triangles']-before['triangles'] in (576,3696,4070,9866,12450) and r['meshes'].keys()==before['meshes'].keys()
            assert {key for key,value in r['meshes'].items() if value!=before['meshes'][key]}=={'city_39','detail_39'}
        x=p+k*(w+g);y=136+i*(h+61)
        label(x,y-30,('ДО','ПОСЛЕ')[k],20,[gold,cold][k],True)
        label(x+[66,117][k],y-30,note,21)
        assert im.size==(w,h)
        canvas.paste(im,(x,y))
 label(p,canvas.height-35,'P35M   /   Blender 4.3.2 Cycles   •   Одинаковые камеры, диагностический свет, вне UE',20,mute)
 label(canvas.width-p,canvas.height-35,'© Участники OpenStreetMap  ·  ODbL 1.0',18,mute,False,'rm')
 canvas.save(root/(dest+'.jpg'),quality=95,subsampling=0)
(root/'pairs.json').write_text(json.dumps(report,indent=2)+'\n')
