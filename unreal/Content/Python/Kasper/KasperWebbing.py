"""Periodic dyed webbing in the open strip of Kasper's existing Body atlas."""
import numpy as np
from PIL import Image

from KasperSkin import SIZE

PERIOD_MM = 168.
WIDTH_MM = 42.
# Both boundaries of a repeat sit between texels. Duplicate vertices on
# the geometry at every wrap, keeping the ending length fraction equal to 1.
# Length spans exactly 384 binary16 increments in this U range and 105
# BC blocks. Both sides of the wrap keep the same sub-texel phase in UE.
_ORIGIN = (1788, 504)
_PIXELS = (420, 105)
_BOX = (1776, 492, 2224, 620)


def uv(length_fraction, width_fraction):
    """Map two equally sized 1D arrays in [0,1] to the P35H body UV chart."""
    s, t = (np.asarray(x, dtype=float) for x in (length_fraction, width_fraction))
    if s.ndim != 1 or t.shape != s.shape:
        raise ValueError('Expected paired one-dimensional webbing coordinates')
    st = np.column_stack((s, t))
    if not (np.isfinite(st).all() and ((st >= -1.e-7) & (st <= 1.+1.e-7)).all()):
        raise ValueError('Webbing coordinates outside one repeat')
    return ((_ORIGIN+np.clip(st, 0., 1.)*_PIXELS)/SIZE).astype('<f4')


def _texture():
    """Model groups of yarns in millimetres. Integrate over a texel before packing."""
    w, h = _PIXELS
    samples = 3
    x = (np.arange(w*samples)[None, :]+.5)*PERIOD_MM/(w*samples)
    y = (np.arange(h*samples)[:, None]+.5)*WIDTH_MM/(h*samples)
    tau = 2.*np.pi
    phase = tau*x/PERIOD_MM
    edge = np.minimum(y, WIDTH_MM-y)
    rng = np.random.default_rng(3542)

    # Grouped warp and weft alternate in a 2/2 twill. The small deviations
    # and dye streaks follow the long fibres. All waves close over the repeat.
    warp = 40.*y/WIDTH_MM + .055*np.sin(7.*phase+.46*y)+.027*np.sin(19.*phase+y)
    pick = 160.*x/PERIOD_MM + .055*np.cos(.63*y)+.031*np.sin(11.*phase+.28*y)
    over = .5+.5*np.tanh(2.4*np.cos(.25*tau*(warp-pick)))
    grain = over*np.cos(tau*warp)+(1.-over)*np.cos(tau*pick)
    fuzz = rng.standard_normal(grain.shape)
    yarn = rng.standard_normal(y.shape)
    streak = .6*np.sin(3.*phase+.73*y)+.45*np.cos(5.*phase-.23*y)
    tint = 4.3*grain+3.1*(over-.5)+1.8*yarn+2.7*fuzz+streak
    height = .039*grain+.046*(over-.5)+.011*fuzz+.006*yarn

    # A dense bound edge with two longitudinal cords and short return picks.
    border = np.clip((3.2-edge)/.9, 0., 1.)
    ribs = np.cos(tau*(edge-.62)/1.28)
    bind = ribs+.41*np.cos(192.*phase+.72*ribs)
    tint = (1.-border)*tint+border*(4.7*bind-2.4+2.1*fuzz)
    height = (1.-border)*height+border*(.062*bind+.012*fuzz+.035)

    # Two offset lockstitch rows. A short depression every 3.5 mm marks
    # the needle entry, with a slightly brighter crown spanning the holes.
    far = y > WIDTH_MM*.5
    stitch = 48.*x/PERIOD_MM+.42*far
    d = edge-3.65-.059*np.sin(9.*phase+2.*far)-.048*np.sin(tau*stitch)
    hole = np.exp(-((stitch-np.rint(stitch))/.104)**2)
    line = np.exp(-(d/.33)**2)*(1.-hole)
    seat = np.exp(-(d/.58)**2)
    tint += 19.*line-4.8*seat-9.*hole*seat
    height += .157*line-.039*seat-.05*hole*seat

    def integrate(a):
        return a.reshape(h, samples, w, samples).mean(axis=(1, 3))

    rgb = np.array([44., 40., 47.])+integrate(tint)[:, :, None]
    # OpenGL normal convention as in KasperSkin. UE flips green on import.
    # Horizontal differentiation wraps, including the two seam texels.
    dx = (np.roll(height, -1, 1)-np.roll(height, 1, 1))*(w*samples/(2.*PERIOD_MM))
    dy = np.gradient(height, WIDTH_MM/(h*samples), axis=0)
    n = np.stack((-integrate(dx), integrate(dy), np.ones((h, w))), axis=2)
    n /= np.linalg.norm(n, axis=2, keepdims=True)
    return tuple(np.clip(np.rint(a), 0, 255).astype('u1') for a in (rgb, 127.5*(n+1.)))


def finish(garment, color, normal):
    """After skin layout and texture passes, before merging the webbing geometry."""
    if any(sheet.size != SIZE or sheet.mode != 'RGB' for sheet in (color, normal)):
        raise ValueError('Unexpected webbing atlas')
    x0, y0, x1, y1 = _BOX
    start, stop = np.asarray(_BOX).reshape(2, 2)
    tri = (garment['uv']*SIZE)[garment['triangles']]
    lo, hi = tri.min(1), tri.max(1)
    if not np.isfinite(tri).all() or ((lo < stop+8).all(1) & (hi > start-8).all(1)).any():
        raise ValueError('Webbing chart overlaps existing garment UVs')
    u, v = _ORIGIN
    w, h = _PIXELS
    sheets = color.copy(), normal.copy()
    for sheet, tile in zip(sheets, _texture()):
        tile = np.pad(tile, ((0, 0), (u-x0, x1-u-w), (0, 0)), mode='wrap')
        tile = np.pad(tile, ((v-y0, y1-v-h), (0, 0), (0, 0)), mode='edge')
        sheet.paste(Image.fromarray(tile), (x0, y0))
    return sheets
