"""Orthographic Cycles inspection of a groove and a mould mark on the Samara.
Use the same four inputs as RoadCrease.py and a new folder for the images.
"""
import json
import os
import subprocess
import sys
from pathlib import Path
from contextlib import ExitStack

import numpy as np

sys.path.insert(0,str(Path(__file__).resolve().parent))

# Road, model, side, wet, camber, tick, partial. Face, width in world mm.
CASES = [((281,3,1,0,20,60,0),15354,.15),
         ((52,3,1,0,20,22,1),26029,.046)]


def unit(v):
    return v/np.linalg.norm(v)


def extract(poses, partial, full, before, out):
    from RoadCrease import SOURCE, load, read, dims, normals, shape, dispatch, compile_contact
    rows = read(poses)
    report = []
    with ExitStack() as stack:
        shaders = [dispatch(stack,compile_contact(os.environ.get('DXC','dxc'),src),65536)
                   for src in (before,SOURCE)]
        for key, face, width in CASES:
            r = rows[key]
            v,f = load(partial if key[-1] else full, key[1], key[2])
            scale = 10.*dims(r)
            ref = unit(normals(v[:,:3]*scale, f)[face])
            pair = [shape(v,r,s)*scale for s in shaders]
            directions = [unit(normals(q,f)[face]) for q in pair]
            # The short edge almost collapses onto one point. Keep its
            # midpoint and the same adjacent triangles in both images.
            a = pair[0][f[face]]
            i = np.argmin(np.linalg.norm(a-np.roll(a,-1,axis=0),axis=1))
            ends = f[face][[i,(i+1)%3]]
            mid = np.mean([q[ends].mean(0) for q in pair],axis=0)
            z = unit(sum(directions))
            y = unit(np.cross(z,a[(i+2)%3]-a[i]))
            x = np.cross(y,z)
            axes = np.stack((x,y,z),axis=1)
            _, seam = np.unique(v[:,:3],axis=0,return_inverse=True)
            seam = seam.reshape(-1)
            ids = np.flatnonzero(np.isin(seam[f],seam[ends]).sum(1)==2)
            info = dict(key=key,face=face,faces=ids.tolist(),width_mm=width,
                        centre_mm=mid.tolist(),axes=axes.tolist())
            for label,q,n in zip(('before','after'),pair,directions):
                angle = np.degrees(np.arccos(np.clip(ref@n,-1.,1.)))
                info[label] = dict(angle=angle,area_mm2=.5*np.linalg.norm(normals(q,f)[face]))
                tri = (q[f[ids]]-mid)@axes
                labels = np.where((ids==face)&(angle>90.),2,1)
                np.savez(out/f'{face}-{label}.npz',tri=tri,labels=labels)
            if not info['before']['angle']>90.>info['after']['angle']:
                raise ValueError(('different geometry or material',key,face))
            info['shift_mm'] = np.linalg.norm(pair[0][f[face]]-pair[1][f[face]],axis=1).max()
            report.append(info)
    (out/'Camera.json').write_text(json.dumps(report,indent=2)+'\n')
    return report


def board(out, report):
    from PIL import Image, ImageDraw, ImageFont
    paper = Image.new('RGB',(1888,1344),'#0c1723')
    draw = ImageDraw.Draw(paper)
    def label(x,y,text,size,color='#edf3f9',bold=False,right=False):
        font = ImageFont.truetype('DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf',size)
        draw.text((x,y),text,font=font,fill=color,anchor='rm' if right else 'lm')
    label(28,49,'ВАЗ-2114    /    Сжатие шины на уклоне',40,bold=True)
    label(1860,49,'Blender Cycles   ·   вне UE',29,'#7de6cc',True,True)
    label(28,106,'Правое переднее колесо   /   Оранжевый цвет отмечает разворот нормали больше чем на 90°',27,'#b9cbdc')
    for j,(title,info) in enumerate(zip(('Канавка протектора   ·   грунт','Край маркировки   ·   асфальт'),report)):
        y = 174+553*j
        face = info['face']
        label(28,y,f'{title}   /   Участок {info["key"][0]}   /   Грань {face}',27,bold=True)
        label(1860,y,f'Ширина кадра {info["width_mm"]:.3f} мм'.replace('.',','),25,'#b9cbdc',right=True)
        for i,name in enumerate(('before','after')):
            x = 28+932*i
            with Image.open(out/f'{face}-{name}.png') as im:
                paper.paste(im,(x,y+34))
            label(x,y+467,('ДО','ПОСЛЕ')[i],28,('#ffce89','#7de6cc')[i],True)
            value = f'Угол к исходной нормали   {info[name]["angle"]:.3f}°'
            label(x+144,y+467,value.replace('.',','),26)
    label(28,1301,'P35M   /   Поза C++   /   Смещения DXC и Vulkan   /   Микрофрагменты в одном масштабе внутри каждой пары',24,'#b9cbdc')
    paper.save(out/'RoadCrease.jpg',quality=95,subsampling=0)


if __name__=='__main__':
    if '--' in sys.argv:
        import StampSection
        StampSection.CASES = {face:(None,width,None) for _,face,width in CASES}
        StampSection.blender(Path(sys.argv[-1]))
    else:
        poses,partial,full,before,out = map(Path,sys.argv[1:])
        out.mkdir(parents=True,exist_ok=True)
        report = extract(poses,partial,full,before,out)
        subprocess.run(['blender','-b','--factory-startup','-t','2','--python-exit-code','1',
                        '--python',str(Path(__file__).resolve()),'--',str(out.resolve())],check=True)
        board(out,report)
