"""Paired road-normal views of the right front tyre at 0.2 rad camber.
blender -b --factory-startup -t 3 --python-exit-code 1 --python Tests/BankedView.py -- render DIR
python3 -B Tests/BankedView.py sheet DIR
"""
from pathlib import Path
import sys

import numpy as np

sys.path.insert(0,str(Path(__file__).resolve().parent))
import SplitFootprintView as view


TICKS = {3:26,17:25}
W,H = view.WIDTH,view.HEIGHT
DETAIL = 124


def submerged_patch(xyz,faces):
    # Vertex extrema alone can miss a triangle crossing the frame edge
    # above the road, but reaching z=0 outside the frame.
    tri = xyz[faces]
    below = tri[:,:,2]<0.
    i,j = np.nonzero(below!=np.roll(below,-1,axis=1))
    a,b = tri[i,j],tri[i,(j+1)%3]
    edge = a[:,:2] + (b-a)[:,:2]*a[:,2:]/(a-b)[:,2:]
    submerged = tri[below]
    if not len(submerged):
        raise ValueError('empty road patch')
    return submerged[submerged[:,2].argmin()],np.vstack((submerged[:,:2],edge))


def inspect(out):
    span = 54
    depths = {}
    for model,tick in TICKS.items():
        for state in view.STATES:
            name = f'{model}-{state}'
            with np.load(out/(name+'.npz')) as src:
                low,xy = submerged_patch(src['xyz'],src['faces'])
                if int(src['tick'])!=tick or abs(low[2]*10.-float(src['low']))>.001:
                    raise ValueError(('pose or road depth mismatch',name))
            # Same orthographic camera for all four views. Leave at least
            # 1 cm around every submerged triangle, including at high camber.
            extent = np.abs(xy).max(axis=0)+1.
            span = max(span,int(np.ceil(2.*max(extent*[1.,W/H]))))
            depths[name] = -10.*float(low[2])
    print('frame width (cm)',span,'maximum depths (mm)',depths)
    return span,depths


def render(out):
    from unittest.mock import patch
    span,_ = inspect(out)
    # Retain the original Cycles lights, sampling and signed depth ramp.
    with patch.multiple(view,WIDTH=2*W,HEIGHT=2*H,frame_cm=lambda tick:span):
        view.render(out)


def detail_box(images):
    # The window with the largest total RGB difference is identical for
    # both views. A summed-area table avoids scanning each crop separately.
    from PIL import ImageChops
    diff = np.asarray(ImageChops.difference(*images)).sum(axis=2,dtype=np.int32)
    integral = np.pad(diff,((1,0),(1,0)))
    integral.cumsum(0,out=integral)
    integral.cumsum(1,out=integral)
    w,h = W//2,DETAIL//2
    score = integral[h:,w:]-integral[:-h,w:]-integral[h:,:-w]+integral[:-h,:-w]
    if score.max()==0:
        raise ValueError('no visible difference in paired renders')
    y,x = np.unravel_index(score.argmax(),score.shape)
    return int(x),int(y)


def sheet(out):
    from PIL import Image,ImageDraw,ImageFont
    span,depths = inspect(out)
    board = Image.new('RGB',(1060,1150),'#0f1720')
    draw = ImageDraw.Draw(board)
    def label(x,y,s,size,color='#eef4fa',bold=False,anchor='lm'):
        font = ImageFont.truetype('DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf',size)
        draw.text((x,y),s,fill=color,font=font,anchor=anchor)
    label(18,34,'Разорванная шина при развале 0,2 рад',30,bold=True)
    label(18,76,f'Правая передняя шина    /    Вид снизу по нормали к дороге    /    Ширина кадра {span} см',19,'#b8cfde')
    for row,(model,tick) in enumerate(TICKS.items()):
        y = 138+463*row
        full = []
        for state in view.STATES:
            with Image.open(out/f'{model}-{state}.png') as img:
                if img.size!=(2*W,2*H):
                    raise ValueError(('unexpected render dimensions',img.filename,img.size))
                full.append(img.convert('RGB'))
        thumbs = [img.resize((W,H),Image.Resampling.LANCZOS) for img in full]
        left,top = detail_box(thumbs)
        for col,state in enumerate(view.STATES):
            x = 18+col*(W+12)
            name = f'{model}-{state}'
            label(x,y-20,view.NAMES[model]+f'   ·   Шаг {tick}',18,bold=True)
            mm = f'{depths[name]:.3f}'.replace('.',',')
            label(x+W-10,y-20,('До','После')[col]+f'   {mm} мм',19,bold=True,anchor='rm')
            board.paste(thumbs[col],(x,y))
            detail = full[col].crop((2*left,2*top,2*left+W,2*top+DETAIL))
            board.paste(detail,(x,y+H+6))
            box = (x+left,y+top,x+left+W//2-1,y+top+DETAIL//2-1)
            draw.rectangle(box,outline='#20313e',width=3)
            draw.rectangle(box,outline='#ffe9a8',width=2)
    label(18,1043,'Над кадром — максимальная глубина под плоскостью дороги.',18)
    label(666,1043,'до 2 мм',18,'#76e8bd',True)
    label(806,1043,'глубже 2 мм',18,'#ffb071',True)
    label(18,1080,'В рамке — участок с наибольшей разницей в цвете. Под каждым кадром он увеличен вдвое.',18,'#ffe9a8')
    label(18,1119,'Blender Cycles    /    P35M после DXC и Vulkan    /    Диагностические цвета    /    Вне UE',18,'#b8cfde')
    board.save(out/'Banked.jpg',quality=92,subsampling=0)


if __name__=='__main__':
    mode,folder = sys.argv[-2:]
    {'sheet':sheet,'render':render}[mode](Path(folder))
