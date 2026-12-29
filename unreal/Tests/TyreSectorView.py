"""Matched inspection of the loaded left MT tyre. See Docs/Handoff/TyreMotion.md."""
import argparse
from contextlib import ExitStack
import os
from pathlib import Path
import sys

import numpy as np

sys.path.insert(0,str(Path(__file__).resolve().parent))
import TrailCutView as studio

WIDTH_MM = 2.
TIP, FACE = 42913, 35671


def capture(out,cuts,guard,material):
    from LandingTrace import SOURCE, dims, load, read, shape
    from TyreDispatch import contact_body, compile_body, compression_stage, dispatch
    from TyreMotion import cpu, profile

    out.mkdir(parents=True,exist_ok=True)
    v,f = load(cuts,17,-1)
    if not np.array_equal(f[FACE],[42911,TIP,42912]):
        raise ValueError('unexpected Niva incision topology')
    row = read(guard)[17,-1,0,0,0,46]
    expected = cpu(v[:,:3],row,profile(v,f,17)[0],compressed=False)[TIP]
    used = np.flatnonzero(np.isin(f,f[FACE]).any(axis=1))
    ids, remap = np.unique(f[used],return_inverse=True)
    local = np.flatnonzero(used==FACE).item()
    with ExitStack() as stack:
        for state,source in zip(studio.STATES,(material,SOURCE)):
            # Inspect sector rounding before the shared tread compression.
            body = contact_body(source)
            if source==SOURCE:
                body = body.replace(compression_stage(body),'')
            shader = dispatch(stack,compile_body(os.getenv('DXC','dxc'),body),65536)
            xyz = 10.*(shape(v,row,shader)-expected)*dims(row)
            err = np.linalg.norm(xyz[TIP])
            if not np.array_equal(xyz[TIP],xyz[42916]) or not np.isfinite(xyz).all():
                raise ValueError('split or invalid seam')
            if state=='after' and err>.005:
                raise ValueError(('wrong sector',err))
            np.savez(out/(state+'.npz'),xyz=xyz[ids],faces=remap.reshape(-1,3),face=local,error=err)
            print(state,'mm',err,'tip',xyz[TIP])


def frames(out):
    # One fixed basis, looking along the lug edge. The CPU position of the
    # measured tip is at the centre of the image in both versions.
    n = studio.unit(np.array([-.14,.31,1.]))
    right = studio.unit(np.cross([0.,1.,0.],n))
    basis = np.array([right,np.cross(n,right),n])
    for state in studio.STATES:
        with np.load(out/(state+'.npz')) as data:
            frame = dict(data)
        frame['local'] = (frame['xyz']@basis.T)*(studio.WIDTH/WIDTH_MM)
        yield frame


def board(out):
    from PIL import Image,ImageDraw,ImageFont
    pic = Image.new('RGB',(1256,558),'#101820')
    d = ImageDraw.Draw(pic)
    def line(x,y,msg,size,ink='#ecf4fa',bold=False):
        font = ImageFont.truetype('DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf',size)
        d.text((x,y),msg,fill=ink,font=font,anchor='lm')
    line(20,34,'Нива MT    /    Кромка шашки при приземлении',31,bold=True)
    line(20,75,'Левая передняя шина    ·    Шаг 46    ·    Грань 35671    ·    Ширина каждого кадра 2 мм',21,'#b1c7d7')
    for i,(name,item) in enumerate(zip(studio.STATES,frames(out))):
        x = 20+616*i
        ink = '#7ff1c7' if i else '#ffa27a'
        line(x,119,'После' if i else 'До',23,ink,True)
        delta = f"{1000.*float(item['error']):.2f}".replace('.',',')
        line(x+138,119,'Отклонение от расчёта    '+delta+' мкм',20)
        with Image.open(out/(name+'.jpg')) as photo:
            assert photo.size==studio.SIZE
            pic.paste(photo,(x,148))
        for dx in (-1,1):
            d.line((x+300+dx*7,308,x+300+dx*18,308),fill='white',width=2)
            d.line((x+300,308+dx*7,x+300,308+dx*18),fill='white',width=2)
        d.rectangle((x+14,421,x+206,457),fill='#101820')
        d.line((x+24,439,x+99,439),fill='white',width=4)
        line(x+111,439,'0,25 мм',17)
    line(20,502,'Перекрестие показывает расчётное положение вершины. Цветом выделена одна и та же грань.',20)
    line(20,537,'Blender 4.3 Cycles    /    P35M после HLSL    /    Одна камера и свет    /    Вне UE',20,'#9edacd')
    pic.save(out/'TyreMotion.jpg',quality=91,subsampling=0)


if __name__=='__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('mode',choices=('capture','render','board'))
    cli.add_argument('out',type=Path)
    cli.add_argument('inputs',nargs='*',type=Path)
    args = cli.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else None)
    if args.mode=='capture':
        capture(args.out,*args.inputs)
    elif args.mode=='render':
        studio.render(args.out,frames(args.out))
    else:
        board(args.out)
