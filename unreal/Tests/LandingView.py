"""Matched Blender comparisons of the Step immediately before suspension reload.
The road is synthetic. Use P35M wheels, both actor traces and both HLSL revisions.
"""
import csv
from pathlib import Path
import os
import subprocess
import sys
import numpy as np
sys.path.insert(0,str(Path(__file__).resolve().parent))
from GradeView import blender, MODELS, STATES, rim, unit

GRADE=3.


def export(cuts,wheels,base,after,material,out):
    from contextlib import ExitStack
    from LandingTrace import read, load, dims, plane, shape, SOURCE
    from TyreDispatch import dispatch,compile_contact
    with ExitStack() as stack:
        for name,src,folder in zip(STATES,(material,SOURCE),(base,after)):
            shader=dispatch(stack,compile_contact(os.environ.get('DXC','dxc'),src),65536)
            data=read(folder/'guard.csv')
            for m,(label,_) in MODELS.items():
                r=data[m,-1,0,.03,-.02,29]
                if r['support']>=0 or bool(r['weight'])!=(name=='after'):
                    raise ValueError('wrong contact phase')
                v,f=load(cuts,m,-1)
                n=unit(plane(r)/dims(r))
                x=unit(np.array([n[2],0.,-n[0]]))
                axes=np.column_stack((x,np.cross(n,x),n))
                def world(points):
                    return 10.*((points*dims(r))@axes+[0.,0.,r['height']])
                tyre=world(shape(v,r,shader))
                used=np.unique(f)
                low=tyre[used[np.argmin(tyre[used,2])]]
                xyz,faces,labels=[tyre],[f],[np.zeros(len(f),'i')]
                count=len(tyre)
                for pts,tri in rim(wheels/f'stock_{label}_rim2_l.p35'):
                    xyz.append(world(pts))
                    faces.append(tri+count)
                    labels.append(np.ones(len(tri),'i'))
                    count+=len(pts)
                np.savez_compressed(out/f'{m}_{GRADE}_{name}.npz',xyz=np.vstack(xyz),
                    faces=np.vstack(faces),labels=np.concatenate(labels),height=r['height']*10,low=low)


def board(out,trace):
    from PIL import Image,ImageDraw,ImageFont
    with trace.open() as source:
        rows=[{k:float(x) for k,x in r.items()} for r in csv.DictReader(source)]
    samples={(r['id'],r['tick']):r for r in rows if r['side']==-1 and not r['wet'] and r['grade']==.03}
    canvas=Image.new('RGB',(1760,2400),'#0e1924')
    draw=ImageDraw.Draw(canvas)
    def label(x,y,title,size=25,color='#deedf5',bold=False,anchor='lm'):
        font=ImageFont.truetype('DejaVuSans'+('-Bold' if bold else '')+'.ttf',size)
        draw.text((x,y),title,font=font,fill=color,anchor=anchor)
    before,after='#ffad64','#72ded2'
    label(28,47,'Приземление после разрыва боковины',42,bold=True)
    label(1732,47,'Blender Cycles  ·  вне UE',28,after,True,'rm')
    label(28,103,'Шаг 29 при 120 Гц   /   Переднее левое колесо   /   Подъём 3%   /   Поперечный уклон −2%   /   Сухо',27)
    for m,y in ((3,167),(17,1221)):
        label(28,y,MODELS[m][1],32,bold=True)
        for i,state in enumerate(STATES):
            x=28+864*i
            name=f'{m}_{GRADE}_{state}'
            low=-np.load(out/(name+'.npz'))['low'][2]
            ref=-samples[m,29][state+'_low']
            if abs(low-ref)>.001: raise ValueError(('trace',low,ref))
            label(x,y+54,('ДО','ПОСЛЕ')[i],27,(before,after)[i],True)
            label(x+840,y+54,('Ниже плоскости на %.2f мм'%low).replace('.',','),26,anchor='rm')
            for kind,top,span,centre in [('side',y+86,1060 if m==3 else 1290,300 if m==3 else 360),
                                          ('contact',y+607,180,6)]:
                src=Image.open(out/(name+'_'+kind+'.png')).convert('RGB')
                w,h=src.size
                canvas.paste(src,(x,top))
                y0=top+h*.5+centre*w/span
                rise=.005*GRADE*w
                draw.line((x,y0+rise,x+w-1,y0-rise),fill='#f6cf73',width=2)
        label(28,y+895,'Погружение резины',24,bold=True)
        label(28,y+932,'по шагам шасси, мм',23)
        label(28,y+977,'До',24,before,True)
        label(105,y+977,'После',24,after,True)
        for v in [0,7,14]:
            t=y+984-7*v
            label(381,t,str(v),19,anchor='rm')
            draw.line((396,t,1720,t),fill='#3b5366')
        for j in range(26,34):
            x=450+(j-26)*174
            label(x,y+1010,str(j),19,'#f6cf73' if j==29 else '#bed4df',j==29,'mm')
            for k,name in enumerate(STATES):
                v=max(0.,-samples[m,j][name+'_low'])
                if v>0:
                    draw.rectangle((x-41+42*k,y+984-7*v,x-3+42*k,y+984),fill=(before,after)[k])
    label(28,2298,'Золотая линия показывает касательную к дороге. Оранжевым выделена часть шины ниже этой плоскости.',25,'#f6cf73')
    label(28,2350,'P35M проекта   /   Поза из C++   /   TYRE_CONTACT на Vulkan SwiftShader   /   Стендовые условия   /   Камеры попарно совпадают',22)
    canvas.save(out/'Touchdown.jpg',quality=95,subsampling=0)


if __name__=='__main__':
    if '--' in sys.argv:
        blender(Path(sys.argv[-1]),(GRADE,),fixed_camera=True)
    else:
        cuts,wheels,base,after,material,trace,out=map(Path,sys.argv[1:])
        out.mkdir(parents=True,exist_ok=True)
        export(cuts,wheels,base,after,material,out)
        subprocess.run(['blender','-b','--factory-startup','-t','2','--python-exit-code','1',
                        '--python',str(Path(__file__).resolve()),'--',str(out.resolve())],check=True)
        board(out,trace)
