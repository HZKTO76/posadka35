"""Kasper Ramen, cylindrical skin strip below the rolled jersey. Units in mm."""
import numpy as np
from PIL import Image

from KasperSkin import SIZE

_PAD = 16
_W, _H = SIZE[0]-2*_PAD, 480
_DU, _DV = 315.*2.*np.pi/_W, 375./_H


def _noise(rng, pitch_u, pitch_v):
    """Bicubic noise. Continue past the rear cut before resampling."""
    nu = round(_W*_DU/pitch_u)
    nv = round(_H*_DV/pitch_v)
    field = rng.standard_normal((nv, nu), dtype='f4')
    padded = np.pad(field, ((0, 0), (2, 2)), mode='wrap')
    return np.asarray(Image.fromarray(padded).resize(
        (_W, _H), Image.Resampling.BICUBIC, box=(2., 0., nu+2., nv)))


def _hair(rng, x, y, patch):
    # Fine vellus and scattered darker follicles. Hair above the navel
    # grows downwards. Below it, longer strands rise along the midline.
    spine = x+.059*y+2.2*np.sin(.069*y)
    trail = np.exp(-(spine/(28.-.07*y))**2)*(.59-.41*np.tanh(y/36.))
    density = (.018+.115*trail)*np.clip(1.+.21*patch, .32, 1.84)
    density *= 1.-np.exp(-(x/13.)**2-(y/10.)**2)
    row, col = np.nonzero(rng.random((_H, _W), dtype='f4') < density)
    local = trail[row, col]
    dx, dy = spine[row, col], y[row, 0]
    angle = np.arctan2(-.84*np.sin(dx/315.)*np.tanh(abs(dx)/97.), np.tanh((dy+3.)/24.))
    angle += rng.normal(.08, .51, len(col))
    bend = rng.normal(.06, .32, len(col))
    length = rng.uniform(1.7, 4.4, len(col))*(1.+.65*local)
    alpha = rng.uniform(.20, .95, len(col))*(1.+.73*local)
    # Deposit tapered strokes with subpixel coverage. The angle is
    # measured from +V (down). Only U wraps onto the other chart edge.
    nap = np.zeros((_H, _W), dtype='f4')
    for t in np.linspace(0., 1., 10):
        u = col+t*length*np.sin(angle+t*bend)/_DU
        v = np.clip(row+t*length*np.cos(angle+t*bend)/_DV, 0., _H-1.01)
        i, j = np.floor(u).astype(int), np.floor(v).astype(int)
        coverage = alpha*(1.-.76*t)*length/(10.*_DV)
        for a in (i, i+1):
            for b in (j, j+1):
                weight = (1.-abs(u-a))*(1.-abs(v-b))*coverage
                np.add.at(nap, (b, a % _W), weight)
    return np.minimum(nap, 1.8)


def _spots(rng, x, y, fine):
    # Small warm pigment islands, with a few individually placed marks.
    # Assess each within its own footprint and wrap across the rear cut.
    marks = [(-194., 22., 1.4), (156., 57., 1.1), (241., -29., 1.6),
             (-27., -23., .96), (86., -73., .94), (-133., 91., .82)]
    random_marks = zip(rng.uniform(x.min(), x.max(), 98),
                       rng.uniform(y.min(), y.max(), 98), rng.uniform(.42, 1.08, 98))
    spots = np.zeros((_H, _W), dtype='f4')
    for u, v, radius in [*marks, *random_marks]:
        i = int(round((u-x[0, 0])/_DU))
        j = int(round((y[0, 0]-v)/_DV))
        a = np.arange(i-6, i+7)
        b = np.arange(max(0, j-7), min(_H, j+8))
        sx = (a*_DU+x[0, 0]-u)/radius
        sy = (y[b]-v)/radius+rng.uniform(-.36, .36)*sx
        footprint = np.exp(-.85*sx**2-sy**2)*rng.uniform(.49, 1.)
        spots[np.ix_(b, a % _W)] += footprint
    return np.clip(spots*(1.+.16*fine), 0., 1.)


def _folds(x, y, crepe, patch):
    # The depression itself belongs to the mesh. The shallow compression
    # lines flare away from it, with a softer ridge on the lower lip.
    line = y+.00094*x*x-.039*x+.64*np.sin(.063*x)+.51*patch
    gather = np.exp(-(x/69.)**2)
    groove = np.exp(-(line/1.82)**2)*gather
    rim = np.exp(-((line+3.3)/3.1)**2)*gather
    recess = np.exp(-(x/11.8)**2-((y+.07*x)/6.6)**2)
    # Short discontinuous oblique folds on the flanks, wandering in
    # height and tapering towards the centre. No lighting baked in.
    side = np.exp(-((abs(x)-331.)/139.)**2)
    arc = y+32.-.136*(abs(x)-319.)+5.1*np.sin(.018*x)+.74*patch
    tuck = side*(np.exp(-(arc/2.8)**2)+.47*np.exp(-((arc+8.6)/2.1)**2))
    tuck *= np.clip(.72+.25*patch, 0., 1.)
    grain = crepe*(.23+.72*side+.55*np.exp(-(y/20.)**2)*gather)
    color = .95*grain-7.1*groove+1.8*rim-4.2*tuck
    height = .030*grain-.24*groove+.10*rim-.14*tuck
    return color, height, recess


def _normal(height):
    # OpenGL tangent convention. The image rows point down. Use a
    # periodic central difference across the cylinder's rear UV cut.
    nx = (np.roll(height, 1, axis=1)-np.roll(height, -1, axis=1))/(2.*_DU)
    ny = np.gradient(height, _DV, axis=0)
    normals = np.stack((nx, ny, np.ones_like(nx)), axis=2)
    normals /= np.linalg.norm(normals, axis=2, keepdims=True)
    return 127.5*(1.+normals)


def _surface():
    rng = np.random.default_rng(350712)
    # Texel centres, relative to the navel at theta=-.0127, Y=1004.5.
    x = (np.arange(_W, dtype='f4')[None, :]+.5-_W/2)*_DU+.0127*315.
    y = 1190.-(np.arange(_H, dtype='f4')[:, None]+.5)*_DV-1004.5
    patch = _noise(rng, 18.1, 15.3)
    tissue = _noise(rng, 5.4, 4.1)
    fine = _noise(rng, 1.71, 1.46)
    crepe = _noise(rng, 10.4, 1.64)
    grains = rng.standard_normal((_H, _W), dtype='f4')
    pores = np.maximum(0., fine+.42*grains-1.66)
    nap = _hair(rng, x, y, patch)
    spots = _spots(rng, x, y, fine)
    fold, height, recess = _folds(x, y, crepe, patch)
    height += .013*fine+.007*grains-.038*pores+.047*spots+.012*nap
    # Adjacent forearm charts are about sRGB (208,149,131). The area
    # under the shirt is a little paler. Modulate blood and pigment apart.
    warmth = 1.23*_noise(rng, 12.6, 9.1)+.45*tissue+.32*fine
    warmth += 1.6*np.exp(-(x/48.)**2-(y/16.)**2)
    tint = 1.52*patch+1.72*tissue+1.44*fine+1.07*grains+fold-10.*pores
    tint -= 18.*nap+55.*spots
    rgb = np.empty((_H, _W, 3), dtype='f4')
    rgb[:] = (212., 155., 137.)
    rgb += tint[:, :, None]*np.array([.95, 1., .91], dtype='f4')
    rgb += warmth[:, :, None]*np.array([.86, -1.94, -1.68], dtype='f4')
    rgb -= recess[:, :, None]*np.array([21., 34., 28.], dtype='f4')
    return rgb, _normal(height)


def extend(color, normal):
    """Append one padded 2208 x 480 chart to both RGB maps, without resampling."""
    if any(m.mode != 'RGB' or m.size != SIZE for m in (color, normal)):
        raise ValueError('Unexpected Kasper body atlas')
    result = []
    for src, patch in zip((color, normal), _surface()):
        data = np.clip(np.rint(patch), 0., 255.).astype('u1')
        data = np.pad(data, ((0, 0), (_PAD, _PAD), (0, 0)), mode='wrap')
        data = np.pad(data, ((_PAD, _PAD), (0, 0), (0, 0)), mode='edge')
        dst = Image.new('RGB', (src.width, src.height+len(data)))
        dst.paste(src)
        dst.paste(Image.fromarray(data), (0, src.height))
        result.append(dst)
    return tuple(result)
