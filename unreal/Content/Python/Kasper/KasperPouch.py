"""Original small zip pouch on the back of the shoulder strap, fixed pose.

The rear isn't visible in the provided views. Fit the padded back to the
actual webbing and map the nylon shell into spare space on the body sheet.
"""
import numpy as np
from PIL import Image

import KasperSkin
from KasperSling import LONG, ACROSS, CENTRE, _unit
from KasperSpecs import _wire

ORIGIN = np.array([204., 496.])
BOX = (18, 412, 390, 581)
ANCHOR = CENTRE*np.array([1., 1., 0.])-50*LONG


def _fit(strap):
    p = strap['positions'].astype(float)*1000.-ANCHOR
    x, y, z = p@LONG, p@ACROSS, -p[:, 2]
    panel = (abs(x) < 115) & (z > 100)
    if panel.sum() < 400:
        raise ValueError('Missing rear strap')

    def basis(a, b):
        u, v = a/128., b/60.
        return np.stack((np.ones_like(u), u, v, u*v, u*u, u**3, u*u*v), -1)

    m = basis(x[panel], y[panel])
    coeff = np.linalg.lstsq(m, z[panel], rcond=None)[0]
    # The innermost face of the rear pad rests on top of the webbing.
    coeff[0] += (z[panel]-m@coeff).max()+1.46
    return lambda a, b: basis(a, b)@coeff


def _loft(x, y):
    u, v = x/128., y/60.
    # Round the cloth corners and taper the gusset towards the lower end.
    rim = np.sqrt(np.maximum(0., (1-u**24)*(1-v**12)))
    a, b = x*(1-.052*v**8), y*(1.-.11*u**8)
    tape = np.clip((106.-abs(x))*.1, 0., 1.)
    fold = .87*np.sin(.094*x-.071*y)*np.exp(-((abs(y)-44.)/14.)**2)
    fold += .58*np.sin(.28*y+.1*x)*np.exp(-((x+111.)/15.)**2)
    zipway = tape*(1.2*np.exp(-((y+23.)/2.5)**2)-2.1*np.exp(-((y+23.)/7.)**2))
    seam = np.minimum(128-abs(x), 60-abs(y))
    welt = 1.7*np.exp(-((seam-5.)/1.6)**2)-.86*np.exp(-((seam-9.)/1.6)**2)
    top = 21.+rim*(20.+2.6*u+5.8*(1.-v*v)*(1.-u*u)+fold+zipway+welt)
    return a, b, top, 21.*(1.-rim)


def _point(a, b, d):
    return ANCHOR+a[..., None]*LONG+b[..., None]*ACROSS-np.stack((0.*d, 0.*d, d), -1)


def _shell(base):
    def steps(length, count):
        edge = length-np.array([10, 8, 6, 4.5, 3, 1.5, .42, 0])
        return np.r_[-edge[::-1], np.linspace(-length+13, length-13, count), edge]
    y = steps(60., 23)
    y = np.sort(np.r_[y[y > -14], y[y < -32], np.arange(-31., -14, 2)])
    x, y = np.meshgrid(steps(128., 41), y)
    a, b, outer, inner = _loft(x, y)
    positions = np.vstack([_point(a, b, base(a, b)+d).reshape(-1, 3) for d in (outer, inner)])
    ids = np.arange(x.size).reshape(x.shape)
    p, q = ids[:-1, :-1].ravel(), ids[1:, :-1].ravel()
    # Cut the four corners towards the interior. A chord between two
    # boundary points would create coplanar triangles between the panels.
    reverse = (p == ids[0, 0]) | (p == ids[-2, -2])
    t = np.stack((p, p+1, q, q, p+1, q+1), -1)
    t[reverse] = np.stack((p, p+1, q+1, p, q+1, q), -1)[reverse]
    t = t.reshape(-1, 3)
    faces = np.vstack((t, t[:, ::-1]+x.size)).astype('<i4')
    # At the gusset, smooth over the two UV charts without sharing the
    # opposite bitangent signs of the two cloth panels.
    i, j, k = positions[faces].transpose(1, 0, 2)
    n = _unit(np.cross(j-i, k-i))
    normals = np.zeros_like(positions)
    np.add.at(normals, faces.ravel(), np.repeat(n, 3, axis=0))
    rim = ids[(abs(x) == 128.) | (abs(y) == 60.)]
    normals[rim] += normals[rim+x.size]
    normals[rim+x.size] = normals[rim]
    # The inside is a plain pad. Restrict its UV to the untrimmed textile.
    st = np.stack((x, y), -1).reshape(-1, 2)
    uv = (ORIGIN + np.vstack((st, st*[.86, .4]+[0., 15.]))*1.22)/KasperSkin.SIZE
    colors = np.zeros((len(positions), 4), 'u1')
    colors[:, 0], colors[:, 3] = 186, 255
    colors[ids[(abs(y+23.) < 3.) & (abs(x) < 101)], 0] = 103
    return dict(positions=(positions*.001).astype('<f4'), normals=_unit(normals).astype('<f4'),
                triangles=faces, uv=uv.astype('<f4'), colors=colors,
                joints=np.tile(np.array([2, 0, 0, 0], 'u1'), (len(positions), 1)),
                weights=np.tile(np.array([255, 0, 0, 0], 'u1'), (len(positions), 1)))


def _pull(base):
    # A cast runner and a closed finger loop in the stamped metal pull.
    def seat(path):
        x, y, z = path.T
        a, b, height, _ = _loft(x, y)
        return _point(a, b, base(a, b)+height+z)
    rail = np.array([[84., -23., 2.1], [86., -23., 2.35], [93., -23., 2.45], [96., -23., 2.2]])
    angle = 2*np.pi*np.arange(48)/48
    u, v = np.cos(angle), np.sin(angle)
    loop = np.column_stack((76.+15.*u, -26.+3.*u+5.7*v, 5.11+1.1*u))
    parts = [_wire(seat(rail), 8.4, 3.7,
                   ACROSS, (36, 37, 43, 99)),
             _wire(seat(loop), 1.85, 2.25, [0., 0., -1.], (62, 62, 64, 86), loop=True, sides=10)]
    (p, t, c), (q, f, d) = parts
    xyz = np.vstack((p, q))
    tri = np.vstack((t, f+len(p))).astype('<i4')
    i, j, k = xyz[tri].transpose(1, 0, 2)
    normals = np.zeros_like(xyz)
    np.add.at(normals, tri.ravel(), np.repeat(_unit(np.cross(j-i, k-i)), 3, axis=0))
    return dict(positions=(xyz*.001).astype('<f4'), normals=_unit(normals).astype('<f4'),
                triangles=tri, uv=np.tile(np.array([-1., 0.], '<f4'), (len(xyz), 1)),
                colors=np.vstack((np.tile(c, (len(p), 1)), np.tile(d, (len(q), 1)))).astype('u1'),
                joints=np.tile(np.array([4, 0, 0, 0], 'u1'), (len(xyz), 1)),
                weights=np.tile(np.array([255, 0, 0, 0], 'u1'), (len(xyz), 1)))


def build(strap):
    base = _fit(strap)
    return _shell(base), _pull(base)


def finish(body, color, normal):
    x0, y0, x1, y1 = BOX
    tri = (body['uv']*KasperSkin.SIZE)[body['triangles']]
    gap = np.maximum(tri.min(1)-(x1, y1), (x0, y0)-tri.max(1)).max(1)
    if gap.min() < 8.:
        raise ValueError('Occupied pouch UV space')
    y, x = np.mgrid[y0:y1, x0:x1]
    x, y = (x+.5-ORIGIN[0])/1.22, (y+.5-ORIGIN[1])/1.22
    fiber = np.random.default_rng(347).normal(size=x.shape)
    thread = np.sin(2.57*x)*np.sin(2.57*y)
    seam = np.minimum(128-abs(x), 60-abs(y))
    piping = np.exp(-((seam-5.)/1.5)**2)
    tooth = (np.cos(2*np.pi*x/3.2+1.31*np.sign(y+23.))+.75)
    zipline = (abs(x) < 100) & (abs(y+23.) < 2.38)
    tape = (abs(x) < 102) & (abs(y+23.) < 7.)
    needle = (np.sin(1.74*(x+y)) > -.3) & ((abs(seam-9.) < .56) |
             ((abs(x) < 102) & (abs(abs(y+23.)-6.) < .52)))
    grain = 3.6*fiber+4.1*thread
    panel = grain-11.*piping-9.*tape+26.*needle+zipline*(27.+16.*tooth)
    relief = grain*.012+.22*needle+.48*zipline*tooth
    dy, dx = np.gradient(relief*1.22)
    n = _unit(np.stack((-dx, dy, np.ones_like(dx)), -1))
    result = []
    for src, patch in ((color, [38., 39., 46.]+panel[..., None]), (normal, (n+1)*127.5)):
        image = np.array(src)
        image[y0:y1, x0:x1] = np.clip(np.rint(patch), 0, 255).astype('u1')
        result.append(Image.fromarray(image))
    return result
