"""Recover the inner leg seams from the fitted garment, working in millimetres."""
import numpy as np

from KasperCloth import _weld, _smooth as ease
from KasperStance import _normals


def _inseam(p, faces, weld, strength):
    # Relax both copies of each UV seam together. Keep the silhouette, hems
    # and boundaries of the patch anchored to the original garment.
    indices = weld[faces]
    edges = np.column_stack((indices.ravel(), np.roll(indices, 1, axis=1).ravel()))
    undirected = np.unique(np.sort(edges, axis=1), axis=0)
    a, b = np.concatenate((undirected, undirected[:, ::-1])).T
    first = np.unique(weld, return_index=True)[1]
    points = p[first]
    degree = np.bincount(a, minlength=len(points))
    weights = (.43*strength[first]/np.maximum(degree, 1))[:, None]
    for _ in range(14):
        delta = np.zeros_like(points)
        np.add.at(delta, a, points[b]-points[a])
        points += delta*weights
    return points[weld]


def fit(body):
    p = body['positions']
    select = (body['kind'] == 1) & (body['uv'][:, 1] >= .515)
    tri = body['triangles']
    if (select[tri].all(1) != select[tri].any(1)).any() or not select.any():
        raise ValueError('Unexpected trouser layout')
    f = tri[select[tri[:, 0]]]
    original = p.astype('f8')*1000.
    x, y, z = original.T
    q = original.copy()

    # A trouser leg goes as far as 55 mm across the centre plane. Identify
    # the wearer’s right/left by skeletal attachment, not the sign of X.
    joint = body['joints']
    links = np.isin(joint, (13, 14, 15)).astype(float)-np.isin(joint, (17, 18, 19))
    load = (links*body['weights']).sum(1)/255.
    side = load/np.sqrt(load**2+.036)
    lift = np.interp(y, [410, 460, 510, 545, 610, 660, 730, 780, 814, 831, 852, 882],
                    [0, 0, 4, 12, 25, 35, 47, 57, 62, 56, 19, 0])
    q[:, 0] += 1.12*side*lift*ease(227, -61, side*x)
    belt = ease(829, 896, y)*ease(961, 918, y)
    q[:, 0] *= 1.-.079*belt
    q[:, 2] -= (z-33)*.090*belt
    q[~select] = original[~select]
    strength = ease(145, 10, abs(x))*ease(490, 640, y)*ease(890, 846, y)*select
    q = _inseam(q, f, _weld(p, body['kind']), strength)

    # Folds behind bent knees and diagonal drag lines from the sides of the hips.
    # Vary the fall over the two legs. Positive Z is the front of the wearer.
    across = (abs(q[:, 0])-96.)/100.
    phase = np.sign(x)
    front = ease(27, 91, z)
    rear = ease(-31, -84, z)
    def ridge(t, width):
        return np.exp(-(t/width)**2)-.75*np.exp(-((t-width*1.3)/width)**2)
    knee = y-480.+phase*14.
    crease = -rear*(5.*ridge(knee+24.*across, 20.)+3.*ridge(knee-47.-31.*across, 17.))
    crease += front*3.7*ridge(knee+37.-22.*across, 21.)
    hip = y-784.-45.*across-24.*phase
    crease += front*ease(14, 80, abs(q[:, 0]))*ease(857, 805, y)*(
        4.6*ridge(hip, 19.)+2.5*ridge(hip+52.+13.*across, 15.))
    active = select & (y > 270.) & (y < 1000.)
    q[active, 2] += crease[active]
    out = p.copy()
    out[active] = q[active]*.001
    return dict(body, positions=out, normals=_normals(body, out))


def twill(body, color, normal):
    """Add the seam, wear and woven nap only to the two trouser islands.

    A texel covers ~2.25 mm on average. Filter yarn groups into the response
    and use the geometric position of the knee and outer leg for wear.
    """
    from PIL import Image
    if color.size != (2240, 1136) or normal.size != color.size:
        raise ValueError('Unexpected Kasper garment atlas size')
    x0, y0, x1, y1 = 932, 583, 1628, 1098
    select = (body['kind'] == 1) & (body['uv'][:, 1] >= .515)
    uv = body['uv']*color.size-(x0+.5, y0+.5)
    outside = (uv < 3).any(1) | (uv > [x1-x0-4, y1-y0-4]).any(1)
    if not np.array_equal(select, ~outside):
        raise ValueError('Unexpected overlap in Kasper atlas')
    tri = body['triangles']
    f = tri[select[tri[:, 0]]]
    h, w = y1-y0, x1-x0
    xyz = np.zeros((h, w, 3), dtype='f4')
    # Interpolate the actual mesh through its UV split. The leg is a pair
    # of independent charts, so a row in one chart need not match the other.
    for ids in f:
        a, b, c = uv[ids]
        lo, hi = np.min(uv[ids], axis=0), np.max(uv[ids], axis=0)
        left, top = np.ceil(lo).astype(int)
        right, bottom = np.floor(hi).astype(int)
        if left > right or top > bottom:
            continue
        y, x = np.ogrid[top:bottom+1, left:right+1]
        e, g = b-a, c-a
        det = e[0]*g[1]-e[1]*g[0]
        u = ((x-a[0])*g[1]-(y-a[1])*g[0])/det
        v = ((y-a[1])*e[0]-(x-a[0])*e[1])/det
        valid = (u >= 0.) & (v >= 0.) & (u+v <= 1.)
        m, n = np.nonzero(valid)
        xyz[top+m, left+n] = np.column_stack((1-u[valid]-v[valid], u[valid], v[valid])) @ body['positions'][ids]
    x, y, z = np.moveaxis(xyz*1000., -1, 0)
    inside = y > 0
    if not 215000 < inside.sum() < 240000:
        raise ValueError('Unexpected trouser coverage')
    ypix, xpix = np.mgrid[:h, :w]
    rng = np.random.default_rng(353)
    def noise(step_x, step_y):
        a = rng.standard_normal((h//step_y, w//step_x)).astype('f4')
        return np.asarray(Image.fromarray(a).resize((w, h), Image.Resampling.BICUBIC))
    fibres = .52*noise(1, 1)+.32*noise(2, 9)+.27*noise(6, 1)
    fade = noise(22, 18)
    nap = np.sin(1.84*xpix+1.04*ypix+.47*fade)
    # Raised, double-stitched outer seam runs just forward of the lateral line.
    side = ease(113, 158, abs(x))
    line = z-4.-36.*ease(420, 857, y)-3.*np.sin(.024*y)*np.sign(x)
    seam = np.exp(-(line/4.8)**2)*side
    ridges = np.exp(-((abs(line)-3.6)/1.65)**2)*side
    stitches = ridges*(.64+.36*np.cos(y*1.01))
    knee = ease(13, 78, z)*np.exp(-((y-494.+14.*np.sign(x))/105.)**2)
    ankle = ease(240, 86, y)
    height = .024*fibres+.011*nap+.12*seam+.065*stitches
    rgb, normals = np.array(color), np.array(normal)
    patch = rgb[y0:y1, x0:x1].astype('f4')
    multiplier = 1.+.056*fibres+.025*nap+.031*fade+.098*knee+.042*ankle-.12*seam+.32*stitches
    patch[inside] *= multiplier[inside, None]
    rgb[y0:y1, x0:x1] = np.clip(np.rint(patch), 0, 255).astype('u1')
    # Do not create a ridge where an island ends.
    dx, dy = np.gradient(height, axis=1), np.gradient(height, axis=0)
    inner = inside.copy()
    for axis in (0, 1):
        inner &= np.roll(inside, 1, axis) & np.roll(inside, -1, axis)
    area = normals[y0:y1, x0:x1]
    vec = area[inner]/127.5-1.
    vec[:, 0] -= dx[inner]
    vec[:, 1] += dy[inner]
    vec /= np.linalg.norm(vec, axis=1, keepdims=True)
    area[inner] = np.rint(127.5*(vec+1)).astype('u1')
    return Image.fromarray(rgb), Image.fromarray(normals)
