"""Fixed pose comparison just before the old contact switch on a 3% slope.
BoundaryTrace supplies the weights at -0.001 mm. Camera and scale are held
fixed across each pair. This is a synthetic sweep, not a UE frame.
"""
from contextlib import ExitStack
import csv
import os
from pathlib import Path
import subprocess
import sys

import numpy as np

sys.path.insert(0,str(Path(__file__).resolve().parent))
from GradeView import blender, MODELS, STATES
from LandingView import save_pair_member

GRADE = 3.
WIDTH = .500


def read_trace(file):
    with file.open() as src:
        return [{k:(v if k=='phase' else float(v)) for k,v in row.items()}
                for row in csv.DictReader(src) if float(row['side'])==-1 and float(row['grade'])==.03]


def export(cuts,wheels,base,material,trace,out):
    from LandingTrace import read, SOURCE, plane
    from TyreDispatch import dispatch,compile_contact
    data = read(base/'guard.csv')
    with ExitStack() as stack:
        for name,src,col in zip(STATES,(material,SOURCE),('old','new')):
            shader = dispatch(stack,compile_contact(os.environ.get('DXC','dxc'),src),65536)
            for m,(label,_) in MODELS.items():
                a, = (row for row in trace if row['id']==m and row['phase']=='axis' and row['depth_mm']<0.)
                r = data[m,-1,0,.03,-.02,int(a['tick'])].copy()
                if r['support']>=0 or abs(a['depth_mm']+.001)>1.e-9:
                    raise ValueError('wrong sample')
                n = plane(r)
                height = (28.48-r['drop'])*np.hypot(n[0],n[2])+10.23*abs(n[1])-a['depth_mm']*.1
                r.update(c20=n[0],c21=n[1],c22=n[2],height=height,c23=height,weight=a[col+'_w'])
                save_pair_member(cuts,wheels,out,m,label,r,shader,name,GRADE)
                low = np.load(out/f'{m}_{GRADE}_{name}.npz')['low']
                if abs(low[2]-a[col+'_low'])>.001 or abs(low[0])>=WIDTH*500:
                    raise ValueError(('profile mismatch',low,a))


def board(out,trace):
    from PIL import Image,ImageDraw,ImageFont
    image=Image.new('RGB',(1760,2380),'#0c1722')
    draw=ImageDraw.Draw(image)
    colors=('#ffae67','#6aead5')
    pale='#b7cdda'
    def text(x,y,words,size=24,color='#e3eef5',bold=False,anchor='lm'):
        font=ImageFont.truetype('DejaVuSans'+('-Bold' if bold else '')+'.ttf',size)
        draw.text((x,y),words,font=font,fill=color,anchor=anchor)
    def mm(v):
        return ('%.2f мм'%v).replace('.',',')
    text(28,45,'Первое касание разорванной шины',44,bold=True)
    text(1732,46,'Blender 4.3.2 Cycles  /  вне UE',27,colors[1],True,'rm')
    text(28,102,'Переднее левое колесо   /   Подъём 3%   /   Поперечный уклон −2%   /   До прежнего порога осталось 0,001 мм',26,pale)
    for m,y in ((3,165),(17,1217)):
        text(28,y,MODELS[m][1],31,bold=True)
        text(1732,y,'Стенд   /   Фиксированный угол поворота колеса',24,pale,False,'rm')
        rows=[a for a in trace if a['id']==m and a['phase']!='bevel']
        if len(rows)!=23:
            raise ValueError(('incomplete approach',m))
        for i,(state,prefix) in enumerate(zip(STATES,('old','new'))):
            x=28+i*864
            text(x,y+51,('ДО','ПОСЛЕ')[i],28,colors[i],True)
            low=rows[-2][prefix+'_low']
            text(x+840,y+51,('Ниже плоскости на ' if low<0 else 'Зазор до плоскости ')+mm(abs(low)),26,anchor='rm')
            for kind,top,span,centre in [('side',y+83,1060 if m==3 else 1290,300 if m==3 else 360),
                                         ('contact',y+603,WIDTH*1000.,6)]:
                cut=Image.open(out/f'{m}_{GRADE}_{state}_{kind}.png').convert('RGB')
                w,h=cut.size
                image.paste(cut,(x,top))
                zero=top+h*.5+centre*w/span
                draw.line((x,zero+.005*GRADE*w,x+w-1,zero-.005*GRADE*w),fill='#f6cf73',width=2)
        text(28,y+895,'Погружение, мм',25,bold=True)
        text(28,y+933,'при опускании оси',23,pale)
        text(28,y+975,'До',24,colors[0],True)
        text(110,y+975,'После',24,colors[1],True)
        for value in (0,3,6):
            z=y+986-value*18
            text(355,z,str(value),20,pale,anchor='rm')
            draw.line((370,z,1715,z),fill='#405267')
        for i,prefix in enumerate(('old','new')):
            points=[(370+1345*(1+a['depth_mm']/a['span_mm']),y+986-18*max(0.,-a[prefix+'_low'])) for a in rows]
            draw.line(points,fill=colors[i],width=4)
            for x,z in points[1:]:
                draw.ellipse((x-4,z-4,x+4,z+4),fill=colors[i])
        text(370,y+1014,'Начало касания по расчёту',20,pale)
        text(1715,y+1014,'Прежний порог',20,pale,anchor='rm')
    text(28,2287,'Золотая линия показывает уклон, оранжевый цвет выделяет резину под поверхностью. Камеры в паре совпадают.',24,'#f6cf73')
    text(28,2337,'Геометрия P35M   /   Ориентация из Step   /   Расстояния заданы на стенде   /   Шейдер TYRE_CONTACT на Vulkan SwiftShader',22,pale)
    image.save(out/'Boundary.jpg',quality=95,subsampling=0)


if __name__=='__main__':
    if '--' in sys.argv:
        blender(Path(sys.argv[-1]),(GRADE,),fixed_camera=True,contact_width=WIDTH)
    else:
        cuts,wheels,base,material,file,out=map(Path,sys.argv[1:])
        out.mkdir(parents=True,exist_ok=True)
        trace=read_trace(file)
        export(cuts,wheels,base,material,trace,out)
        subprocess.run(['blender','-b','--factory-startup','-t','2','--python-exit-code','1',
                        '--python',str(Path(__file__).resolve()),'--',str(out.resolve())],check=True)
        board(out,trace)
