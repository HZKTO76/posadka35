"""Original ink artwork for Kasper's yellow cotton jersey. Coordinates in mm."""
from functools import lru_cache
import numpy as np
from PIL import Image, ImageDraw

from KasperCloth import _smooth as ease

# Round-ended centre lines, in tenths of the capital height. Avoid a
# platform-specific font dependency in the Win64 and Linux exporters.
_LETTERS = {
    'R': ('0,10 0,0 5,0 6.7,.8 7,2.5 6.4,4.2 5,5 0,5', '3,5 7,10'),
    'a': ('6,10 6,3.5', '6,5 4,3.4 2,3.5 .4,4.8 0,7 .7,9 2,10 4,10 6,8.5'),
    'm': ('0,10 0,3.5', '0,5.5 1.8,3.5 3.4,3.5 5,5 5,10', '5,5 7,3.5 8.6,3.5 10,5 10,10'),
    'e': ('0,6.7 6,6.7 5.6,4.8 4.2,3.5 2,3.5 .5,4.9 0,7 .8,9 2.6,10 4.5,10 5.7,9.4',),
    'n': ('0,10 0,3.5', '0,5.5 2,3.6 4,3.4 5.5,4.4 6,6 6,10'),
    'N': ('0,10 0,0 7,10 7,0',),
    'o': ('3,3.4 1.2,4 0,5.8 0,7.8 1.1,9.5 3,10 4.9,9.5 6,7.8 6,5.8 4.8,4 3,3.4',),
    'd': ('6,0 6,10', '6,5 4,3.4 2,3.5 .4,4.8 0,7 .7,9 2,10 4,10 6,8.5'),
    'l': ('0,0 0,9 .6,10 1.4,10',),
    'S': ('6,1 4,0 2,0 .4,1 0,2.6 .8,4 5.4,5.5 6.5,7 6,9 4,10 2,10 0,9',),
    'u': ('0,3.5 0,8 1.1,9.7 3,10 4.6,9.4 6,8', '6,3.5 6,10'),
    'p': ('0,3.5 0,13', '0,5 1.8,3.5 4,3.5 5.5,4.8 6,7 5.5,8.7 4,10 2,10 0,8.5'),
    'B': ('0,10 0,0 4.5,0 6,.8 6.4,2.5 5.8,4 4,5 0,5', '4,5 6,5.7 6.8,7.5 6,9.3 4.5,10 0,10'),
    'f': ('1,10 1,2 2,0 4,0', '0,3.5 4,3.5'),
    'F': ('0,10 0,0 6,0', '0,4.8 5,4.8'),
    'v': ('0,3.5 3,10 6,3.5',),
    'r': ('0,3.5 0,10', '0,6 1,4.4 2.5,3.5 4,3.5'),
}


@lru_cache(maxsize=3)
def _ink(text, width, height, border):
    paths, cursor = [], 0.
    for c in text:
        if c == ' ':
            cursor += 4.8
            continue
        strokes = [np.array([pair.split(',') for pair in line.split()], float) for line in _LETTERS[c]]
        paths.extend(stroke+[cursor, 0.] for stroke in strokes)
        cursor += max(stroke[:, 0].max() for stroke in strokes)+3.65
    size = (width+32, height*2)
    im = Image.new('L', tuple(4*n for n in size))
    brush = ImageDraw.Draw(im)
    radius = 4*(height*.094+border)
    for path in paths:
        coords = (path*[width/(cursor-3.65), height*.1]+[16, height*.33])*4.
        brush.line(list(map(tuple, coords)), 255, round(2*radius), joint='curve')
        for x, y in coords:
            brush.ellipse((x-radius, y-radius, x+radius, y+radius), 255)
    return np.asarray(im.resize(size, Image.Resampling.LANCZOS), 'f4')/255.


def _sample(sheet, x, y):
    u, v = np.clip(x, 0., sheet.shape[1]-2.), np.clip(y, 0., sheet.shape[0]-2.)
    i, j = u.astype(int), v.astype(int)
    a, b = u-i, v-j
    return ((1.-a)*sheet[j, i]+a*sheet[j, i+1])*(1.-b)+((1.-a)*sheet[j+1, i]+a*sheet[j+1, i+1])*b


def letters(rgb, x, y, front):
    for text, width, h, top, dark, edge in (
        ('Ramen', 269, 46, 1413, True, 0), ('Noodle Soup', 296, 32, 1356, True, 0),
        ('Beef Flavor', 322, 31, 1271, True, 2), ('Beef Flavor', 322, 31, 1271, False, 0)):
        v = top-y
        sheet = _ink(text, width, h, edge)
        u = x+.102*v+width*.5+16.
        layer = front*_sample(sheet, u, v+h*.33)
        rgb += layer[:, None]*(([32., 26., 42.] if dark else [247., 235., 214.])-rgb)


def soup(x, y):
    """Shaded noodle strands, marbled beef, egg and sliced scallions."""
    rng = np.random.default_rng(351229)
    fine = rng.standard_normal(len(x))
    mottling = np.sin(x*.37+y*.39+1.1*np.cos(.132*y))+.65*fine
    rgb = np.array([78., 39., 21.])*(.92+.11*mottling[:, None])
    # Successive bundles curve around different centres. Use a smooth
    # signed-distance edge so strands stay continuous across UV cuts.
    for _ in range(32):
        a, b = rng.uniform(-315., 315.), rng.uniform(-40., 350.)
        span = rng.uniform(38., 108.)
        radius = np.hypot((x-a)*rng.uniform(.66, 1.45), y-b)
        twist = rng.uniform(0., 6.28)+.034*x+.062*y
        d = radius-span+7.*np.sin(twist)+3.*np.sin(.075*x-.05*y)
        cord = (d+4.8) % 9.6-4.8
        roll = np.maximum(0., 1.-(cord/4.75)**2)**.55
        alpha = ease(22., 16., abs(d))*ease(5., 3.7, abs(cord))
        value = .55+.42*roll-.04*cord+.045*mottling+.13*np.exp(-((cord+1.)/1.1)**2)
        rgb += alpha[:, None]*(value[:, None]*[233., 177., 107.]-rgb)
    for a, b, angle in [(201., 76., .65), (138., 197., -.47), (246., 255., -.23), (-236., 41., -.73)]:
        u = (x-a)*np.cos(angle)+(y-b)*np.sin(angle)
        v = (y-b)*np.cos(angle)-(x-a)*np.sin(angle)
        ripple = 2.*np.sin(.18*u)+3.*np.cos(.072*v)+mottling
        curve = ((abs(u)/81.)**3+(abs(v+.0019*u*u)/50.)**3)**(1./3.)+.024*ripple
        fibres = .28*np.sin(.71*v+.8*ripple)+.24*np.cos(1.8*v+.061*u)
        fat = np.exp(-((v-12.-.12*u+ripple)/5.)**2)+.54*ease(.55, .87, curve)
        steak = [165., 61., 30.]+fat[:, None]*[80., 112., 80.]
        steak *= (1.03+.09*mottling+.17*fibres-.46*ease(.79, 1., curve))[:, None]
        rgb += ease(1.05, .95, curve)[:, None]*(steak-rgb)
    u, v = x+141.+.28*(y-165.), y-165.
    egg = np.hypot(u/78., v/101.)+.018*np.cos(.13*u)+.006*mottling
    yolk = np.hypot((u-4.)/47., (v+8.)/53.)
    shade = .94-.26*ease(.7, 1., egg)-.00082*v+.019*mottling
    white = shade[:, None]*[251., 235., 203.]
    gold = np.array([248., 119., 16.])*(.92+.17*yolk+.04*mottling)[:, None]
    gold += (74.*np.exp(-((u+13.)**2+(v+32.)**2)/117.))[:, None]
    white += ease(1.04, .95, yolk)[:, None]*(gold-white)
    rgb += ease(1.03, .98, egg)[:, None]*(white-rgb)
    for _ in range(32):
        a, b = rng.normal(0., 81.), rng.normal(127., 73.)
        angle = rng.uniform(-1.3, 1.3)
        u = ((x-a)*np.cos(angle)+(y-b)*np.sin(angle))/rng.uniform(11., 25.)
        v = ((y-b)*np.cos(angle)-(x-a)*np.sin(angle))/rng.uniform(5., 10.)
        r = np.hypot(u, v)
        leaf = [26., 76., 28.]+ease(1., .53, r)[:, None]*[127., 96., 46.]
        leaf *= (.97-.25*v+.09*mottling)[:, None]
        rgb += (ease(1.15, .85, r)*ease(.18, .43, r))[:, None]*(leaf-rgb)
    return rgb
