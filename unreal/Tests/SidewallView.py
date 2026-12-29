"""Paired Cycles microscope of two mould marks. Isolate each stamp component
and look across its deformed bevel. Field width and coordinates in world mm.
"""
from contextlib import ExitStack
import json
from pathlib import Path
import os
import subprocess
import sys

import numpy as np
sys.path.insert(0, str(Path(__file__).resolve().parent))

# tick, side, grade, bank, triangle, orthographic width
CASES = [(6, -1, 0., 0., 14242, 3.2), (7, 1, .03, -.02, 13585, 4.5)]


def unit(x):
    return x/np.linalg.norm(x)


def export(cuts, guard, before, out):
    from LandingTrace import SOURCE, dims, load, read, shape
    from StampCross import Tyre
    from TyreDispatch import dispatch, compile_contact
    from TyreFootprint import normals
    poses = read(guard)
    report = {}
    with ExitStack() as stack:
        shaders = [dispatch(stack, compile_contact(os.environ.get('DXC', 'dxc'), p), 65536)
                   for p in (before, SOURCE)]
        for tick, side, grade, cross, index, width in CASES:
            row = poses[17,side,0,grade,cross,tick]
            v,f = load(cuts,17,side)
            tyre = Tyre(cuts,17,side)
            if not tyre.prints[index]:
                raise ValueError('Unexpected stamp geometry')
            # Keep the incident patch only, so the opposite face of a
            # folded stroke cannot obscure the bevel being measured.
            touching = np.isin(tyre.faces, tyre.faces[index]).any(axis=1)
            ids = np.flatnonzero(touching & (tyre.labels == tyre.labels[index]))
            xyz = v[:,:3]*dims(row)*10.
            ref = normals(xyz, f)
            pair = [shape(v,row,s)*dims(row)*10. for s in shaders]
            # One fixed camera, aimed between the two centres of the same face.
            centre = np.mean([q[f[index]].mean(0) for q in pair],axis=0)
            direction = unit(normals(pair[0], f)[index])
            if direction[1]*side < 0.:
                direction = -direction
            z = direction
            x = unit(np.cross([0.,0.,1.],z))
            y = np.cross(z,x)
            axes = np.stack([x,y,z],axis=1)
            data = dict(centre_mm=centre.tolist(), axes=axes.tolist(), width_mm=width,
                        face=index, side=side, grade=grade, cross=cross, wet=0)
            for name, q in zip(('before','after'),pair):
                n = normals(q,f)
                cosine = (n*ref).sum(1)/np.maximum(1.e-18,np.linalg.norm(ref,axis=1)*np.linalg.norm(n,axis=1))
                angle = np.degrees(np.arccos(np.clip(cosine,-1.,1.)))
                data[name] = dict(angle=float(angle[index]), area_mm2=float(.5*np.linalg.norm(n[index])))
                tri = (q[f[ids]]-centre)@axes
                labels = np.where(angle[ids]>90.,2,1)
                np.savez(out/f'{tick}-{name}.npz',tri=tri,labels=labels)
            if not data['before']['angle'] > 90. > data['after']['angle']:
                raise ValueError('Unexpected normal direction')
            data['shift_mm'] = float(np.linalg.norm((pair[1]-pair[0])[f[index]],axis=1).max())
            report[tick] = data
    (out/'Camera.json').write_text(json.dumps(report,indent=2)+'\n')
    return report


def board(out, report):
    from PIL import Image, ImageDraw, ImageFont
    paper = Image.new('RGB',(1888,1344),'#0d141d')
    draw = ImageDraw.Draw(paper)

    def label(x,y,value,size,color='#edf5fc',bold=False,align='lm'):
        font = ImageFont.truetype('DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf',size)
        draw.text((x,y),value,font=font,fill=color,anchor=align)

    label(28,49,'Нива МТ   /   Рельеф боковины под нагрузкой',40,bold=True)
    label(1860,49,'Blender Cycles   ·   вне UE',29,'#7de6cc',True,'rm')
    label(28,106,'Изолированный фрагмент оттиска   /   Оранжевым выделены грани с поворотом нормали больше 90°',27,'#b9cbdc')
    for j,(tick,side,_,_,index,width) in enumerate(CASES):
        y = 173+553*j
        row = report[tick]
        wheel = 'Левое переднее' if side<0 else 'Правое переднее'
        label(28,y,f'{wheel}   /   Шаг {tick}   /   Грань {index}   /   Ширина кадра {width:.1f} мм'.replace('.',','),27,bold=True)
        label(1860,y,f'Смещение вершин грани до {row["shift_mm"]:.3f} мм'.replace('.',','),24,'#b9cbdc',False,'rm')
        for i,name in enumerate(('before','after')):
            x = 28+i*932
            with Image.open(out/f'{tick}-{name}.png') as picture:
                paper.paste(picture,(x,y+34))
            label(x,y+466,('ДО','ПОСЛЕ')[i],28,('#ffc78e','#7de6cc')[i],True)
            label(x+146,y+466,f'Угол нормали к исходной  {row[name]["angle"]:.1f}°'.replace('.',','),26)
    label(28,1302,'Сетка P35M   /   Положение колеса из C++   /   Смещение вершин в DXC и Vulkan   /   Камеры совпадают внутри пары',24,'#b9cbdc')
    paper.save(out/'Sidewall.jpg',quality=95,subsampling=0)


if __name__=='__main__':
    if '--' in sys.argv:
        import StampSection
        StampSection.CASES = {tick:(None,width,None) for tick,_,_,_,_,width in CASES}
        StampSection.blender(Path(sys.argv[-1]))
    else:
        cuts,guard,before,out = map(Path,sys.argv[1:])
        out.mkdir(parents=True,exist_ok=True)
        report = export(cuts,guard,before,out)
        subprocess.run(['blender','-b','--factory-startup','-t','2','--python-exit-code','1',
                        '--python',str(Path(__file__).resolve()),'--',str(out.resolve())],check=True)
        board(out,report)
