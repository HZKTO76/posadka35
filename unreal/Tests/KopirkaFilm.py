"""Original paper props for «Копирка». No source photos or extracted game assets.

Run from unreal/ with Pillow, numpy and scipy:
  python3 -B Tests/KopirkaFilm.py Content/PosadkaStory/Kopirka

The printed form uses system Liberation 2 fonts (SIL OFL 1.1;
https://github.com/liberationfonts/liberation-fonts), no font files shipped.
The pen paths, seal, scuffs, paper height field and lighting are generated here.
"""
import argparse
from functools import lru_cache
from math import sin, cos, pi
from pathlib import Path
import random

import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter
from scipy.ndimage import gaussian_filter, map_coordinates
from scipy.interpolate import CubicSpline

W, H = 1560, 876
PAGE = 1400, 746
F = np.float32
# In-game ordering. All four are filed under the same customer.
ORDERS = [(184, 'Лак', '665', 'Космос', 2),
          (185, 'Эмаль', '665', 'Космос', 1),
          (186, 'Эмаль', '665', 'Космос', 2),
          (187, 'Эмаль', '606', 'Млечный путь', 2)]


@lru_cache(None)
def font(face, size):
    return ImageFont.truetype(f'Liberation{face}.ttf', size)


def grey(size=PAGE):
    return Image.new('L', size)


def ink_path(pen, pts, width=3, shade=252):
    """Smooth a pen trace between its waypoints. No typeset writing on the back."""
    spline = CubicSpline(range(len(pts)), pts)
    flow = spline(np.linspace(0, len(pts) - 1, len(pts) * 5))
    pen.line(list(map(tuple, flow)), shade, width=width, joint='curve')


def stamp():
    size = 318
    block = grey((size, size))
    d = ImageDraw.Draw(block)
    for r, width in [(153, 4), (146, 2), (108, 2), (103, 2)]:
        d.ellipse((159-r, 159-r, 159+r, 159+r), outline=242, width=width)
    for name, arc, side in [('МАСТЕРСКАЯ АВТОЭМАЛЕЙ', 2.85, 1), ('ВОЛОГОДСКАЯ ОБЛАСТЬ', 2.62, -1)]:
        for c, t in zip(name, np.linspace(-arc/2, arc/2, len(name))):
            tile = grey((46, 46))
            ImageDraw.Draw(tile).text((23, 22), c, 244, font('Sans-Bold', 20), anchor='mm')
            tile = tile.rotate(-side*t*180/pi, Image.Resampling.BICUBIC)
            block.paste(255, (int(136+126*sin(t)), int(136-126*side*cos(t))), tile)
    for x in [33, 285]:
        d.text((x, 160), '*', 255, font('Serif-Bold', 36), anchor='mm')
    for y, text, fs in [(99, 'СКЛАД', 22), (156, 'ТОН-35', 46), (213, 'ХАРОВСК', 23)]:
        d.text((159, y), text, 255, font('Sans-Bold', fs), anchor='mm')
    for y in [120, 191]:
        d.line((75, y, 243, y), 245, 3)
    return block


def printed(index):
    number, product, code, colour, litres = ORDERS[index]
    blank, impact, red, ballpen = [grey() for _ in range(4)]
    d = ImageDraw.Draw(blank)
    def write(x, y, text, fs=21, style='Sans-Regular', anchor='lm', layer=blank):
        ImageDraw.Draw(layer).text((x, y), text, 255, font(style, fs), anchor=anchor)
    def rule(x, y, x2, y2, n=2):
        d.line((x, y, x2, y2), 255, n)
    # Letterhead, warehouse copy, red numbering wheel and registration marks.
    for j in range(3):
        x = 82 + j*20
        d.polygon([(x, 54), (x+13, 54), (x+1, 85), (x-12, 85)], 231)
    write(146, 67, 'ТОН-35', 45, 'Sans-Bold')
    write(70, 107, 'Подбор автоэмалей   •   Харовск', 19)
    write(420, 81, 'НАКЛАДНАЯ  №', 55, 'Serif-Bold')
    write(881, 82, str(number), 68, 'Mono-Bold', layer=red)
    write(1340, 42, 'Форма М-35   /   Экз. 2', 18, 'Serif-Regular', 'rm')
    d.rectangle((1100, 65, 1340, 117), outline=255, width=2)
    rule(1175, 65, 1175, 117); rule(1250, 65, 1250, 117)
    for x, text in [(1137, '16'), (1212, '08'), (1295, 'С-2')]:
        write(x, 90, text, 32, 'Mono-Regular', 'mm', impact)
    rule(63, 143, 1341, 143, 3)
    for x, y, x2, label, value in [(68, 176, 680, 'Отпустил', 'Склад ЛКМ, бокс 3'),
                                   (718, 176, 1340, 'Основание', 'Подбор по коду')]:
        write(x, y, label, 22, 'Serif-Regular')
        write(x+147, y-1, value, 27, 'Mono-Regular', layer=impact)
        rule(x+123, y+18, x2, y+18)
    for x, x2, label, value in [(68, 680, 'Заказчик', 'Царёв'), (718, 1340, 'Автомобиль', 'ВАЗ 2114')]:
        write(x, 246, label, 30, 'Serif-Regular')
        write(x+220, 239, value, 55, 'Mono-Bold', layer=impact)
        rule(x+190, 272, x2, 272)
    cols = [64, 142, 431, 600, 1052, 1212, 1341]
    labels = ['№ п/п', 'Материал', 'Код цвета', 'Наименование цвета', 'Объём', 'Тара']
    values = ['1', product, code, colour, str(litres)+' л', 'ж/б']
    for j, x in enumerate(cols):
        rule(x, 309, x, 545, 3 if j == 0 or j == 6 else 2)
    for y in [309, 366, 460, 502, 545]:
        rule(cols[0], y, cols[-1], y, 3 if y in (309, 366, 545) else 2)
    for i, (a, b) in enumerate(zip(cols, cols[1:])):
        x = (a+b)//2
        write(x, 337, labels[i], 22 if i == 0 else 26, 'Serif-Bold', 'mm')
        write(x, 413, values[i], [36, 56, 54, 55, 54, 31][i], 'Mono-Bold', 'mm', impact)
    for y, label in [(480, '2'), (523, '3')]:
        write(102, y, label, 25, 'Mono-Regular', 'mm', impact)
    write(68, 582, 'Всего наименований', 25, 'Serif-Regular')
    write(322, 576, 'Одно', 29, 'Mono-Regular', layer=impact)
    rule(305, 599, 650, 599)
    write(704, 582, 'Отметка о выдаче', 25, 'Serif-Regular')
    rule(912, 599, 1340, 599)
    for x, word in [(68, 'Отпуск разрешил'), (705, 'Получил')]:
        write(x, 650, word, 25, 'Serif-Regular')
        rule(x+206, 665, x+568, 665)
        write(x+365, 682, '(подпись)', 18, 'Serif-Italic', 'mm')
    write(68, 705, 'тип. 35    зак. 014   тир. 1000', 15, 'Serif-Regular')
    # Signed once per dispatch. The recipient's line is deliberately empty.
    r = random.Random(381 + index)
    blue = ImageDraw.Draw(ballpen)
    ink_path(blue, [(x+r.randrange(-6, 7), y+r.randrange(-4, 5)) for x,y in [
        (276, 657), (358, 611), (332, 641), (301, 661), (381, 618), (390, 621),
        (361, 647), (343, 663), (380, 626), (412, 618), (366, 681), (388, 650),
        (427, 634), (411, 655), (443, 637), (436, 651), (455, 642), (482, 635)]], 3)
    ink_path(blue, [(287, 678), (405, 655), (555+r.randrange(60), 634)], 2)
    ink_path(blue, [(165, 526), (459, 495+r.randrange(15)), (998, 476)], 2, 189)
    tag = stamp().resize((282,282), Image.Resampling.LANCZOS).rotate([8, -17, -9, 14][index], Image.Resampling.BICUBIC)
    ballpen.paste(tag, (1002+r.randrange(58), 446-r.randrange(4)), tag)
    return [np.asarray(a, dtype=F)/255 for a in (blank, impact, red, ballpen)]

def notes():
    """Separate pressure tracks from each half of the duplicate."""
    left, right = grey(), grey()
    def path(mask, x, y, pts, width=8):
        # Ballpoint skips, slanted upstrokes, slight variation in pressure.
        pen = ImageDraw.Draw(mask)
        points = [(x+u-.19*v, y+v-.081*u) for u, v in pts]
        ink_path(pen, points, width, 240)
    def word(mask, x, y, text, width):
        # Letter paths in local units. Separate pen lifts at the bars and dots.
        alphabet = {
            'Г': (112, [[(3,128), (5,71), (3,3)], [(-6,4),(36,2),(87,0)]]),
            'Р': (101, [[(8,127),(7,65),(4,8)],[(-3,11),(54,-1),(87,19),(76,53),(18,69)]]),
            'О': (116, [[(47,5),(8,29),(4,89),(28,124),(82,112),(102,65),(95,18),(63,0),(30,12)]]),
            'М': (134, [[(4,130),(3,55),(5,6),(18,15),(54,84),(78,42),(108,0),(113,52),(120,126)]]),
            'к': (72, [[(8,0),(6,32),(7,79)],[(61,1),(39,26),(8,43),(29,38),(48,54),(66,79)]]),
            'и': (84, [[(5,5),(2,55),(15,79),(44,57),(64,4),(63,43),(64,74),(84,66)]]),
            'о': (85, [[(45,1),(7,20),(4,56),(25,78),(61,67),(70,29),(53,3),(31,6)]]),
            'с': (64, [[(53,15),(42,1),(6,28),(7,65),(33,78),(65,61)]]),
            '0': (87, [[(48,1),(13,19),(3,73),(22,112),(61,90),(73,31),(57,2),(33,8)]]),
            ':': (38, [[(14,32),(15,43)],[(13,81),(14,92)]]),
            '1': (68, [[(-4,31),(26,12),(42,1),(41,41),(44,110)]]),
            '2': (92, [[(2,26),(33,1),(67,8),(70,41),(38,80),(6,110),(31,107),(87,107)]]),
            '3': (92, [[(8,21),(41,2),(76,17),(59,48),(37,55),(59,56),(77,81),(56,108),(17,101)]]),
            'ф': (131, [[(63,-39),(60,34),(61,127)],[(58,20),(31,3),(6,26),(7,67),(36,76),(65,39),
                 (94,2),(117,19),(114,60),(91,77),(63,58)]]),
            'у': (75, [[(2,1),(6,54),(22,73),(57,35),(64,2),(60,76),(46,136),(20,152),(6,126),(74,59)]]),
            'р': (85, [[(6,4),(8,64),(6,144)],[(6,44),(36,4),(63,10),(67,46),(48,76),(20,66),(84,59)]]),
            'г': (70, [[(1,14),(30,0),(54,13),(14,51),(11,71),(34,76),(65,61)]]),
            'н': (85, [[(5,1),(8,38),(7,79)],[(8,40),(31,42),(65,35)],[(64,0),(64,46),(67,71),(83,69)]]),
            'х': (80, [[(1,3),(35,38),(68,81)],[(65,3),(41,33),(3,78)]]),
            '7': (89, [[(6,4),(46,4),(81,2),(53,50),(24,113)],[(24,60),(72,57)]]),
            ' ': (46, [])
        }
        r = random.Random(text)
        off = 0
        for char in text:
            step, strokes = alphabet[char]
            baseline, scale = r.uniform(-3, 3), r.uniform(.94, 1.06)
            for pts in strokes:
                path(mask, x, y, [(u+off, v*scale+baseline) for u,v in pts], width)
            off += step+r.randrange(4, 12)
    word(left, 147, 258, 'ГРОМ', 10)
    word(left, 183, 451, 'киоск', 9)
    path(left, 130, 407, [(0,0), (214,-8), (491,-5)], 5)
    word(right, 827, 201, '00:12', 10)
    word(right, 739, 389, 'фургон', 8)
    word(right, 883, 553, 'х 713', 9)
    return [np.asarray(a, dtype=F)/255 for a in (left,right)]


def noise(rng, scale=1, height=None):
    rows, cols = H//(height or scale)+1, W//scale+1
    if scale == 1 and not height:
        return rng.standard_normal((H,W), dtype=F)
    grid = rng.standard_normal((rows,cols), dtype=F)
    return np.asarray(Image.fromarray(grid).resize((W,H), Image.Resampling.BICUBIC), dtype=F)


def rgb(v):
    return np.array(v,dtype=F)


def mix(base, shade, mask):
    base += (shade-base)*np.clip(mask, 0, 1)[:,:,None]


def desk(x, y):
    rng = np.random.default_rng(9001)
    grain = (4*noise(rng) + 3*noise(rng, 22) + 5*noise(rng, 73) + 2.7*noise(rng, 130, 2))
    grain += (x*.001 - y*.018) + 15*np.exp(-((x-160)**2+(y-33)**2)/2.1e5)
    base = rgb((39,42,42)) + grain[:,:,None]
    # Worn laminate. Broken dark scratches have a thin lip catching the lamp.
    marks = grey((W,H))
    d = ImageDraw.Draw(marks)
    r = random.Random(40)
    for i in range(415):
        a,b = r.randrange(W),r.randrange(H)
        angle = r.gauss(-.28,.77)
        size = r.expovariate(1/43)
        d.line([(a,b),(a+size*cos(angle),b+size*sin(angle))],r.randrange(50,190),1+i%2)
    hair = np.asarray(marks, dtype=F)/255
    base += (52*np.roll(hair,1,axis=0) - 25*hair)[:,:,None]
    return base


def photograph(idx, direction=0):
    back = idx>=4
    n = 2 if back else idx
    rng = np.random.default_rng(761+n)
    def field(*a):
        return noise(rng,*a)
    def fall(t):
        return np.exp(-np.minimum(t*t, 32))
    y,x = np.indices((H,W),dtype=F)
    table = desk(x,y)
    t = [-.024,.035,-.033,.017][n]
    # Frayed, slightly trapezoid sheet with bent edges and fold memory.
    u = ((x-780)*cos(t)+(y-438)*sin(t))*(1-.000017*(y-438))+700
    v = (-(x-780)*sin(t)+(y-438)*cos(t))+373
    if back:
        u = 1400-u
    broad = field(97)
    small = field(7)
    grain = field()
    u += 1.1*field(147)+.14*small+.075*grain
    v += 1.35*field(136)+.085*grain+.13*small
    d = np.minimum.reduce((u,1400-u,v,746-v,u+v-12,2146-u-v-32))
    rag = d + (.52*field(2)+.18*grain+.75*field(11))
    rim = np.minimum(u,1400-u)
    # Punched staple and a compressed paperclip track at the top left.
    a,b = (u-42)*.88+(v-52)*.475, -(u-42)*.475+(v-52)*.88
    holes = np.hypot(a*1.44,np.abs(b)-20)
    clip = np.hypot(a,np.maximum(0,b-29))
    cut = np.minimum(rag,holes-2.85)
    mask = np.clip(cut+.5,0,1)
    shadow = np.roll(mask,(11,7),axis=(0,1))
    table *= (1-.68*gaussian_filter(shadow,7)-.26*gaussian_filter(mask,3))[:,:,None]
    # Age, fibre layer and translucent oil. Back uses the same locations mirrored.
    edge = np.exp(-np.maximum(d,0)/37)
    tone = 5.5*grain+2.5*field(7,1)+1.45*small+1.9*field(28)+2.1*field(146)
    paper = rgb((233,224,202)) + tone[:,:,None]
    paper -= edge[:,:,None]*rgb((12,16,24))
    rust = fall((clip-16)/2.2)*np.clip((b+39)/37,0,1) + .89*fall((holes-3)/2.3)
    mix(paper,rgb((119,73,34)),rust*np.clip(.4+.31*small+.26*broad,0,1))
    oil = np.zeros_like(u)
    r = random.Random(417+n)
    for i in range(31):
        x0 = (1381 if i%3 else 9) + r.gauss(0,37)
        y0 = (611 if i%3 else 290)+r.gauss(0,61)
        radius = r.expovariate(.15)+3 if i else 74
        l = np.hypot((u-x0)*r.uniform(.68,1.2), v-y0) + .028*radius*small + broad*2
        oil += (np.clip((radius-l)/4,0,1)+.47*fall((l-radius)/2.15))*r.uniform(.16,.68)
    oil += fall((np.hypot(u-1259,v-647)-149+small*1.5)/5)*np.clip(.26+field(57)*.24,0,.55)
    mix(paper,rgb((121,84,37)),.48*oil)
    fold = u-674+6*np.sin(v*.007)+1.25*field(37)+2.2*n
    side = v-488-.029*u+.95*field(55)
    q = u+v-251+2*broad
    z = 4.1*broad+2.5*field(47)+.31*field(8)
    for coordinate, strength in [(fold,1.),(side,.42),(q,.28),(u-v-1183,.5),(u+v-2034,.83)]:
        z += strength*(12*fall(coordinate/29)+3.7*fall(coordinate/4)-1.6*fall(coordinate/1.4))
    z += 1.1*fall((clip-16)/2.2)+13*fall(rim/22)
    # Map print onto the bent sheet. Slight loss of toner and ink at the fold.
    holes_in_ink = (field(2)*.036+.07*grain+.28*fall(fold/2.35)+.15*fall(side/1.7))
    def sample(layer):
        return map_coordinates(layer,[v+.08*z,u+.24*z],order=1,mode='nearest')
    layers = printed(n)
    for j, (image, colour) in enumerate(zip(layers,[(38,41,43),(24,30,40),(149,43,32),(24,54,151)])):
        shape = sample(image)
        if back:
            # Only faint ink transfer through the fibres, no clues printed here.
            mix(paper,rgb((74,74,80)),gaussian_filter(shape,1.14)*(.088 if j<3 else .14))
        else:
            opacity = [.93,.97,.94,.83][j] - holes_in_ink
            if j==3:
                opacity += .073*field(38) + .12*small - np.clip((grain-1.2)*.46,0,.59)
            mix(paper,rgb(colour),shape*opacity)
    if back:
        # Oblique light rakes one half at a time. The clue is a ballpoint
        # furrow with compressed lips, shaded only by its surface gradient.
        for facing, mask0 in zip((-1,1),notes()):
            mark = sample(mask0[:, ::-1])*(1+.108*small+.046*grain)
            trough = 2.3*gaussian_filter(mark,1.7)-1.1*gaussian_filter(mark,4.3)
            z -= trough*(.25 if not direction else 12.2 if facing==direction else .39)
    gy,gx = np.gradient(z)
    slope = (gx*.65+gy*.42)*(-1 if back else 1)
    if direction:
        slope = -gx*direction*.88 + gy*.58
    radiance = 1.+np.clip(slope*.145,-.64,.24)
    if direction:
        # Soft occlusion inside the groove survives a reduction to HUD size.
        radiance -= np.clip((gaussian_filter(z,3.5)-z)*.019,0,.165)
    glow = (x-(560+direction*400))**2/1.65e6 + (y-248)**2/1.2e6
    radiance *= (1.03-.227*glow)
    radiance *= 1-.14*fall((rag-2.2)/2.1)
    # A dog-eared corner rises slightly above the sheet, shading the crease.
    dog = 2081-u-v+small*.15
    radiance -= .21*fall((dog-1.5)/2.8)+.075*fall((dog-4)/7)
    radiance += .13*fall((dog+2)/7)
    radiance -= .087*fall((u+v-127)/4.6)
    radiance += .07*fall((u+v-135)/7)
    paper *= radiance[:,:,None]
    mix(table,paper,mask)
    table += (field()*1.35)[:,:,None]
    return Image.fromarray(np.uint8(np.clip(table,0,255))).filter(ImageFilter.GaussianBlur(.31))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('out', type=Path)
    args = parser.parse_args()
    args.out.mkdir(exist_ok=True, parents=True)
    for idx in range(7):
        path = args.out/f'frame{idx}.jpg'
        photo = photograph(idx, {5:-1,6:1}.get(idx,0))
        photo.save(path, quality=95, subsampling=0, optimize=True, progressive=False)
        if path.stat().st_size>2*1024*1024:
            raise ValueError(f'JPEG too big: {path}')
        with Image.open(path) as decoded:
            decoded.load()
            assert decoded.mode=='RGB' and decoded.size==(W,H)
        print(idx,path.stat().st_size,flush=True)


if __name__=='__main__':
    main()
