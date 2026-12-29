"""Draw a transverse section at X=0 through the loaded wheel, in road space.
python3 -B Tests/ShoulderSection.py DIR   # after ShoulderCompare.py
"""
from pathlib import Path
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

from SplitFootprintView import NAMES, STATES


COLORS = ('#ffac68','#68edc0')
TEXT,MUTED = '#eef4fa','#b8cfde'
LEFT,RIGHT,TOP,BOTTOM = 66,98,4,-5  # road Y and Z, mm
S = 3  # supersampling
ZOOM = 30  # pixels per mm relative to the overview


def section(xyz,faces):
    # The two sign-changing edges of each cut triangle form one segment.
    # Keep them paired, even on folds with several layers of rubber.
    tri = xyz[faces]*10.  # cm to mm
    right = tri[:,:,0]>=0.
    i,j = np.nonzero(right!=np.roll(right,-1,axis=1))
    a,b = tri[i,j],tri[i,(j+1)%3]
    points = a[:,1:] + (b-a)[:,1:]*a[:,:1]/(a-b)[:,:1]
    if not np.isfinite(points).all() or not points.size:
        raise ValueError('empty or invalid section')
    return points.reshape(-1,2,2)


def plot(lines,width,height,scale,y0,z0,detail):
    img = Image.new('RGB',(width*S,height*S),'#121e29')
    draw = ImageDraw.Draw(img)
    step = scale*S
    draw.rectangle((0,z0*step,img.width,img.height),'#1c2c38')
    if detail:
        for y in range(LEFT,RIGHT):
            x = (y-y0)*step
            draw.line((x,0,x,img.height),'#324555' if y%5==0 else '#253745',S)
        for z in range(BOTTOM,TOP+1):
            h = (z0-z)*step
            draw.line((0,h,img.width,h),'#324555',S)
    draw.line((0,z0*step,img.width,z0*step),'#a3bcca',S*2)
    for segments,color in zip(lines,COLORS):
        pixels = (segments-[y0,z0])*[step,-step]
        for a,b in pixels:
            draw.line((*a,*b),color if detail else TEXT,2*S if detail else S)
        if detail:
            points = pixels.reshape(-1,2)
            x,y = points[points[:,1].argmax()]
            r = 4*S
            draw.ellipse((x-r,y-r,x+r,y+r),fill=color,outline='#0f1720',width=S)
    if not detail:
        box = ((LEFT-y0)*step,(z0-TOP)*step,(RIGHT-y0)*step,(z0-BOTTOM)*step)
        draw.rectangle(box,outline='#ffd890',width=2*S)
    return img


def sheet(folder):
    board = Image.new('RGB',(1280*S,900*S),'#0f1720')
    draw = ImageDraw.Draw(board)
    def label(x,y,text,size,color=TEXT,bold=False,anchor='lm'):
        font = ImageFont.truetype('DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf',size*S)
        draw.text((x*S,y*S),text,font=font,fill=color,anchor=anchor)
    label(24,38,'Смятие плеча разорванной шины',32,bold=True)
    label(24,82,'Поперечный разрез через ось колеса    /    Правая передняя шина    /    Сухая ровная дорога    /    Шаг 44',20,MUTED)
    for idx,model in enumerate(NAMES):
        lines = []
        top = 126+346*idx
        label(24,top+15,NAMES[model],22,bold=True)
        for k,state in enumerate(STATES):
            with np.load(folder/f'{model}-{state}.npz') as src:
                if int(src['tick'])!=44:
                    raise ValueError('expected Step tick 44')
                path = section(src['xyz'],src['faces'])
            points = path.reshape(-1,2)
            y,z = points[points[:,1].argmin()]
            if not (LEFT<y<RIGHT and BOTTOM<z<0.):
                raise ValueError(('section minimum outside detail',model,state,y,z))
            print(model,state,'section minimum Y,Z (mm)',y,z)
            lines.append(path)
            row = top+206+42*k
            draw.line((24*S,row*S,56*S,row*S),COLORS[k],3*S)
            label(68,row,('До','После')[k],19,COLORS[k])
            label(252,row,f'{-z:.3f} мм'.replace('.',','),19,COLORS[k],True,'rm')
        label(24,top+115,f'Зона увеличения ×{ZOOM}',17,'#ffd890')
        label(24,top+165,'Макс. глубина в разрезе',17,MUTED)
        board.paste(plot(lines,228,52,1,-114,26,False),(24*S,(top+42)*S))
        width,height = (RIGHT-LEFT)*ZOOM,(TOP-BOTTOM)*ZOOM
        board.paste(plot(lines,width,height,ZOOM,LEFT,TOP,True),(296*S,top*S))
        for z in range(BOTTOM+1,TOP):
            label(286,top+ZOOM*(TOP-z),str(z).replace('-','−'),16,MUTED,anchor='rm')
        for y in range(70,RIGHT,5):
            label(296+ZOOM*(y-LEFT),top+height+20,str(y),16,MUTED,anchor='mm')
        label(1240,top+101,'Дорога',17,MUTED,anchor='rm')
    label(24,818,'По горизонтали — расстояние от центра колеса, по вертикали — высота над дорогой. Шаг сетки 1 мм.',19)
    label(24,863,'Технический разрез    /    P35M    /    C++ Step    /    DXC и Vulkan    /    Вне Unreal Engine',18,MUTED)
    board.resize((1280,900),Image.Resampling.LANCZOS).save(folder/'Section.png')


if __name__=='__main__':
    sheet(Path(sys.argv[1]))
