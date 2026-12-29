"""Red cotton under the cross-body strap. Fold axes in P35H millimetres."""
import numpy as np

from KasperCloth import _shirt, _smooth as ease, chart_positions
from KasperDrape import _roll
from KasperSling import ACROSS, CENTRE
from KasperStance import _normals


def _folds(x, y, z):
    # Carry compression away from the two edges of the 42 mm webbing.
    # Keep the contact patch flat so the band can bridge the valleys.
    arm = abs(x)
    edge = (x-CENTRE[0])*ACROSS[0]+(y-CENTRE[1])*ACROSS[1]
    cloth = ease(1469., 1454., y)*ease(1328., 1375., y)
    cloth *= ease(289., 248., arm)*ease(66., 115., z)
    cloth *= ease(1342., 1385., y)+ease(200., 155., arm)*ease(1385., 1342., y)
    band = cloth*ease(25., 41., abs(edge))
    left = band*ease(-136., -76., x)*(edge < 0.)
    right = band*ease(277., 240., x)*(edge > 0.)

    # Folds from the neck gather near the inside of the sling. Two shallower
    # ridges leave the opposite armhole and fade before reaching the first.
    u = x+42.
    scoop = y-1435.+.36*u-.00063*u*u
    line = y-1411.+.47*u-.00032*u*u+3.1*np.sin(.027*u)
    v = x+206.
    lift = y-1403.-.39*v+.0011*v*v
    armhole = band*ease(-56., -176., x)
    # A short fan on the outer side of the band. The upper fold climbs
    # the shoulder while the lower rolls hang off the loaded fabric.
    w = x-158.
    high = y-1423.-.12*w-.0005*w*w
    centre = y-1403.+.12*w-.0012*w*w
    lower = y-1378.+.27*w-.0007*w*w
    # Short buckles in the shoulder cap, above the long load lines.
    crown = y-1454.+.31*w-.0026*w*w
    tuck = y-1457.+.22*u+.0011*u*u
    bulk = left*(5.1*_roll(scoop, 10.8)+4.3*_roll(line, 11.4)
                 +3.0*_roll(tuck, 8.9)*ease(-78., -26., x))
    bulk += armhole*(5.0*_roll(lift, 11.8)+3.9*_roll(lift-27.+.13*v, 9.8))
    bulk += right*(5.6*_roll(high, 9.7)+4.65*_roll(centre, 9.9)
                   +4.6*_roll(crown, 8.8)
                   +4.4*_roll(lower, 12.1)*ease(239., 176., x))
    # Smaller ripples split off the crests. Use the same metric field
    # in the normal and dye maps rather than repeating a tile on the chest.
    split = 2.2*np.sin(.052*x+.021*y)
    fine = left*(.56*_roll(scoop+6.+split, 3.7)+.31*_roll(line-9.+.1*u, 4.2))
    fine += armhole*(.42*_roll(lift+6.+split, 4.)+.27*_roll(lift-31.+.14*v, 3.7))
    fine += right*(.48*_roll(high-12.-.064*w, 3.7)+.39*_roll(centre+8.+split, 3.4)
                   +.31*_roll(lower-7.+.12*w, 4.7))
    fine += left*.49*_roll(tuck+6.+split, 3.9)
    fine += right*.56*_roll(crown-4.+split, 3.5)
    # The knit can only rise a few millimetres where rolls meet.
    return 6.*np.tanh(bulk/6.), 1.34*fine


def fit(body):
    """Fit after hemming while the shirt and strap anchors share a frame."""
    shirt = _shirt(body)
    p = body['positions'].copy()
    x, y, z = p[shirt].astype(float).T*1000.
    bulk, _ = _folds(x, y, z)
    p[shirt, 1] += .00045*bulk
    p[shirt, 2] += .00084*bulk
    return dict(body, positions=p, normals=_normals(body, p))


def finish(body, color, normal):
    """Update front panel texels in the same pose as fit(), before collar drop."""
    from PIL import Image
    if color.size != (2240, 1136) or normal.size != color.size:
        raise ValueError('Unexpected T-shirt maps')
    tri = body['triangles']
    panels = tri[_shirt(body)[tri[:, 0]]][:85616]
    box = (418, 0, 1767, 583)
    xyz = chart_positions(body, panels, box)*1000.
    x, y, z = np.moveaxis(xyz, -1, 0)
    bulk, fine = _folds(x, y, z)
    # The neckline is a welded loop with its own rolled edge. Follow
    # the sewn loop on the cotton panel, avoiding the binding's UV strip.
    from KasperCollar import _neckline
    from KasperDrape import _cover
    loop = _neckline(dict(body, triangles=panels))
    edge = body['positions'][loop].astype(float)*1000.
    near = ((xyz > edge.min(0)-42.) & (xyz < edge.max(0)+42.)).all(2)
    relief, thread = _cover(xyz[near], edge)
    tint = .009*bulk+.072*fine
    tint[near] += .82*thread
    height = .81*fine
    height[near] += relief
    # Derive relief in mm per texel on each side. Reject charts separated
    # by a seam, even where two pieces happen to touch on the sheet.
    live = (tint != 0.) | (height != 0.)
    dy, dx = np.gradient(height)
    for axis, slope in enumerate((dy, dx)):
        step = np.linalg.norm(np.gradient(xyz, axis=axis), axis=2)
        live &= (step > .25) & (step < 4.)
        for direction in (-1, 1):
            live &= np.linalg.norm(xyz-np.roll(xyz, direction, axis=axis), axis=2) < 6.
        slope[live] /= step[live]
    rgb, normals = np.array(color), np.array(normal)
    x0, y0, x1, y1 = box
    patch = rgb[y0:y1, x0:x1]
    # Subtle variation of the worn cotton on the raised sections only.
    patch[live] = np.rint(patch[live]*(1.+tint[live, None])).clip(0., 255.)
    field = normals[y0:y1, x0:x1]
    n = field[live]/127.5-1.
    n[:, 0] -= dx[live]
    n[:, 1] += dy[live]
    n /= np.linalg.norm(n, axis=1, keepdims=True)
    field[live] = np.rint(127.5*(n+1.))
    return Image.fromarray(rgb), Image.fromarray(normals)
