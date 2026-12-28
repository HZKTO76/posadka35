"""From unreal/ after BankCapture + BankSurface. Use actual HLSL-displaced P35M vertices.
Inspection material marks rubber under the tangent plane. No in-engine lighting.
"""
import sys
import os
from pathlib import Path
import csv
import numpy as np

sys.path.insert(0,str(Path(__file__).resolve().parent))
from GradeView import MODELS, STATES, blender, rim, unit

# Road 38, dry, front left wheel, full sidewall tear. Both use the same triangle.
KEY = (38,-1,0,20,11,0)


def export(poses, full, wheels, out, original):
    from contextlib import ExitStack
    from BankSurface import read, PROFILES, mesh
    from TyreDispatch import compile_contact, dispatch
    keys = ('road','side','wet','camber','tick','partial')
    with (poses/'contact.csv').open() as source:
        checks = {(int(r['id']),r['phase']):float(r['low_mm']) for r in csv.DictReader(source)
                  if tuple(int(r[k]) for k in keys)==KEY}
    rates = set()
    with ExitStack() as stack:
        for state,file,phase in zip(STATES, ('poses.csv','fixed.csv'), ('base','fixed')):
            source=original if phase=='base' else Path('Content/Python/make_materials.py')
            shader=dispatch(stack,compile_contact(os.environ.get('DXC','dxc'),source),65536)
            entries = read(poses/file)
            for m,(model,_) in MODELS.items():
                r=entries[(KEY[0],m,*KEY[1:])]
                rates.add(r['grade'])
                v,f=mesh(full/'cut'/f'stock_{PROFILES[m]}_tyre_l.p35')
                up=np.array([r['ux'],r['uy'],r['uz']])
                scale=np.array([r['scale'],r['width'],r['scale']])
                plane=np.array([r['nx'],r['ny'],r['nz']])
                height=r['height']
                cpd=[r['drop'],r['tear'],0.,-1,r['flange'],r['shift'],r['angle'],r['arc'],
                     *([0.]*12),*plane,height,r['weight'],float(m==17),1.]
                result=shader(v,cpd,up)
                n=unit(plane/scale)
                x=unit(np.array([n[2],0.,-n[0]]))
                axes=np.column_stack((x,np.cross(n,x),n))
                def world(points):
                    return 10.*((points*scale)@axes+[0.,0.,height])
                tyre=world(result)
                used=np.unique(f)
                low=tyre[used[np.argmin(tyre[used,2])]]
                if abs(low[2]-checks[m,phase])>.001:
                    raise ValueError(('height mismatch',m,state,low[2],checks[m,phase]))
                xyz,faces,labels=[tyre],[f],[np.zeros(len(f),'i')]
                count=len(tyre)
                for pts,tri in rim(wheels/f'stock_{model}_rim2_l.p35'):
                    xyz.append(world(pts))
                    faces.append(tri+count)
                    labels.append(np.ones(len(tri),'i'))
                    count+=len(pts)
                np.savez_compressed(out/f"{m}_{r['grade']}_{state}.npz",xyz=np.vstack(xyz),faces=np.vstack(faces),
                                    labels=np.concatenate(labels),height=height*10,low=low)
                print(model,state,low,r['cross'],r['air'])
    if len(rates)!=1:
        raise ValueError('camera mismatch')
    return rates.pop()


def board(out,grade):
    from PIL import Image,ImageDraw,ImageFont
    d='#101925'
    canvas=Image.new('RGB',(1758,2060),d)
    draw=ImageDraw.Draw(canvas)
    def label(x,y,s,size=25,ink='#edf5fb',strong=False,anchor='lm'):
        font=ImageFont.truetype('DejaVuSans'+('-Bold' if strong else '')+'.ttf',size)
        draw.text((x,y),s,font=font,fill=ink,anchor=anchor)
    label(26,48,'Железнодорожная улица   /   Разрыв боковины',37,strong=True)
    label(1732,48,'Blender 4.3 Cycles    •    вне UE',26,'#5be0df',True,'rm')
    label(26,99,'Участок 38   •   Переднее левое колесо   •   Сухо   •   Подъём 2,87%   •   Шаг 11 при 120 Гц   •   Старт при 65 км/ч')
    for m,y in [(3,152),(17,1042)]:
        label(26,y,MODELS[m][1],28,'#ffce6a',True)
        for i,state in enumerate(STATES):
            x=26+i*866
            name=f'{m}_{grade}_{state}'
            data=np.load(out/(name+'.npz'))
            label(x,y+50,('ДО','ПОСЛЕ')[i],26,'#5be0df',True)
            label(x+840,y+50,('Погружение резины   %.2f мм'%-data['low'][2]).replace('.',','),anchor='rm')
            for kind,top,span,centre in [('side',y+82,1060 if m==3 else 1290,300 if m==3 else 360),
                                          ('contact',y+605,180,6)]:
                src=Image.open(out/(name+'_'+kind+'.png')).convert('RGB')
                w,h=src.size
                canvas.paste(src,(x,top))
                y0=top+h*.5+centre*w/span
                rise=.005*grade*w
                draw.line((x,y0+rise,x+w-1,y0-rise),fill='#ffce6a',width=2)
    label(26,1924,'Золотая линия — касательная к дороге. Оранжевым выделена часть шины ниже плоскости контакта.',25,'#ffce6a')
    label(26,1970,'P35M проекта   /   Положение ступицы из C++   /   TYRE_CONTACT через Vulkan на CPU   /   Камеры попарно совпадают',23)
    label(26,2016,'Диагностические материалы. Условный свет. Геометрия дороги по данным © участников OpenStreetMap, ODbL 1.0.',22,'#b9cadc')
    canvas.save(out/'Bank.jpg',quality=95,subsampling=0)


if __name__=='__main__':
    if '--' in sys.argv:
        blender(Path(sys.argv[-2]),(float(sys.argv[-1]),),fixed_camera=True)
    else:
        import subprocess
        poses,full,wheels,out,original=map(Path,sys.argv[1:])
        out.mkdir(parents=True,exist_ok=True)
        rate=export(poses,full,wheels,out,original)
        subprocess.run(['blender','-b','--factory-startup','-t','2','--python-exit-code','1',
                        '--python',str(Path(__file__).resolve()),'--',str(out.resolve()),str(rate)],check=True)
        board(out,rate)
