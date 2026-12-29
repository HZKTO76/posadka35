"""Refine the existing garment in metres. Keep original UV islands and skin bindings."""
import numpy as np


def _smooth(a, b, x):
    t = np.clip((x-a)/(b-a), 0., 1.)
    return t*t*(3.-2.*t)


def _shirt(body):
    return (body['kind'] == 1) & (body['uv'][:, 1] < .515)


def _weld(p, k):
    return np.unique(np.column_stack((k, p)), axis=0, return_inverse=True)[1].ravel()


def _subdivide(body, shirt_only):
    """Weld only positions while smoothing. Split vertices at each UV seam."""
    p, tri = body['positions'], body['triangles']
    select = _shirt(body) if shirt_only else body['kind'] == 1
    mask = select[tri]
    if np.any(mask.any(1) != mask.all(1)):
        raise ValueError('Incomplete garment selection')
    old, f = tri[~mask[:, 0]], tri[mask[:, 0]]
    pairs = np.sort(np.stack((f, np.roll(f, -1, axis=1)), axis=2).reshape(-1, 2), axis=1)
    edges, rev = np.unique(pairs, axis=0, return_inverse=True)
    a, b, c = rev.reshape(-1, 3).T+len(p)
    i, j, k = f.T
    indices = np.concatenate((old, np.stack(((i, a, c), (a, j, b), (b, k, c), (a, b, c)), axis=2)
                              .transpose(1, 2, 0).reshape(-1, 3))).astype('i4')
    out = {key: np.concatenate((body[key], body[key][edges].mean(axis=1)))
           for key in ('positions', 'uv', 'normals')}
    out['kind'] = np.r_[body['kind'], body['kind'][edges[:, 0]]]
    out['triangles'] = indices
    skin = np.zeros((len(edges), 25))
    for end in edges.T:
        np.add.at(skin, (np.arange(len(edges))[:, None], body['joints'][end]), body['weights'][end])
    joint = np.argsort(-skin, axis=1, kind='stable')[:, :4]
    weights = np.take_along_axis(skin, joint, axis=1)
    weights = np.rint(weights*(255/weights.sum(1, keepdims=True)))
    weights[:, 0] += 255-weights.sum(1)
    out['joints'] = np.vstack((body['joints'], joint.astype('u1')))
    out['weights'] = np.vstack((body['weights'], weights.astype('u1')))
    # Boundary edges keep the authored collar, cuffs and waistband in place.
    q = out['positions']
    weld = _weld(q, out['kind'])
    split = indices[len(old):]
    path = np.stack((split, np.roll(split, -1, axis=1)), axis=2).reshape(-1, 2)
    unique, count = np.unique(np.sort(weld[path], axis=1), axis=0, return_counts=True)
    boundary = np.isin(weld, unique[count != 2])
    ids = np.unique(split)
    active = ids[~boundary[ids]]
    for scale in (.58, .42):
        delta, degree = np.zeros_like(q), np.zeros(len(q))
        np.add.at(delta, weld[path[:, 0]], q[path[:, 1]]-q[path[:, 0]])
        np.add.at(degree, weld[path[:, 0]], 1.)
        q[active] += scale*delta[weld[active]]/degree[weld[active], None]
    return out


def refine(body):
    shirt = _shirt(body)
    if shirt.sum() != 3008:
        raise ValueError('Unknown T-shirt layout')
    refined = _subdivide(_subdivide(body, False), True)
    t = _shirt(refined)
    p = refined['positions']
    x, y, z = p[t].T
    # Creases run out of the armpit under tension. Gravity bunches fabric
    # above the waist. The sides have deliberately different fan angles.
    ax = np.abs(x)
    folds = np.zeros_like(y)
    for side, pivot, drift in ((1, 1.294, .11), (-1, 1.273, -.12)):
        u = x*side
        span = _smooth(.012, .25, u)*_smooth(.405, .317, u)
        for offset, slope, amp in [(.012, .27, .005), (-.043, .43, .004), (.082, .78, .004)]:
            line = y-pivot-offset+(slope+drift)*(.32-u)+.022*np.sin(u*8.+side)
            folds += span*amp*(np.exp(-((line+.016)/.019)**2)-np.exp(-(line/.012)**2))
    for h, sag, amplitude in [(.938, .78, .004), (1.036, .51, .0035), (1.219, .44, .0025)]:
        v = y-h-sag*x*x-.012*np.sin(14*x+h*17)
        folds += amplitude*(np.exp(-(v/.019)**2)-np.exp(-((v-.024)/.017)**2))
    folds *= _smooth(.02, .20, z)*_smooth(1.48, 1.38, y)*_smooth(.905, .967, y)
    p[t, 2] += folds
    # Preserve original normals on the hands, neck and shoes. Smooth welded
    # islands of the same garment even where the atlas has a split.
    clothes = refined['kind'] == 1
    i = refined['triangles']
    f = i[clothes[i[:, 0]]]
    a, b, c = p[f].astype('f8').transpose(1, 0, 2)
    weld = _weld(p, refined['kind'])
    n = np.zeros_like(p, dtype='f8')
    area = np.cross(b-a, c-a)
    np.add.at(n, weld[f].ravel(), np.repeat(area, 3, axis=0))
    live = n[weld[clothes]]
    length = np.linalg.norm(live, axis=1)
    if length.min() < 1.e-12 or np.linalg.norm(area, axis=1).min() < 1.e-12:
        raise ValueError('Collapsed cloth')
    refined['normals'][clothes] = live/length[:, None]
    return refined


def jersey(color, normal):
    """Bake dyed cotton fibre and an oblique jersey weave on the shirt island.

    Pixel pitch of the source colour atlas is about 1.72 mm per texel. The
    result uses the 2240×1136 colour resolution for both maps, so this models
    groups of loops, not individual textile fibres.
    """
    from PIL import Image
    rgb = np.asarray(color, dtype='f4').copy()
    n = np.asarray(normal.resize(color.size), dtype='f4')/127.5-1.
    h, w = rgb.shape[:2]
    if (w, h) != (2240, 1136):
        raise ValueError('Unexpected garment atlas')
    y, x = np.mgrid[:h, :w].astype('f4')
    r, g, b = np.moveaxis(rgb, -1, 0)
    mask = (r > 137) & (g < 94) & (b < 77) & (y < .52*h) & (x < .79*w)
    # Use a stable local noise sequence, independent from project/game RNG.
    rng = np.random.default_rng(358)
    def fibre(scale_x, scale_y):
        tile = rng.standard_normal((h//scale_y, w//scale_x)).astype('f4')
        return np.asarray(Image.fromarray(tile).resize((w, h), Image.Resampling.BICUBIC))
    fleck = fibre(1, 1)
    yarn = fibre(5, 1)
    wash = fibre(31, 21)
    rows = 2.51*y+.13*np.sin(.04*x)
    wale = 2.76*x+.89*np.sin(rows*.54)+.17*wash
    knit = np.sin(wale)*np.cos(rows)
    tint = 1.+.022*fleck+.029*yarn+.016*wash+.026*knit
    rgb[mask] *= tint[mask, None]*[.99, 1.14, 1.18]
    n[:, :, 0] += mask*(.039*np.cos(wale)+.022*fleck)
    n[:, :, 1] += mask*(.033*np.cos(rows)+.02*yarn)
    n /= np.maximum(.001, np.linalg.norm(n, axis=2, keepdims=True))
    return (Image.fromarray(np.clip(np.rint(rgb), 0, 255).astype('u1')),
            Image.fromarray(np.clip(np.rint(127.5*(n+1)), 0, 255).astype('u1')))


def chart_positions(body, faces, box, atlas_size=(2240, 1136)):
    """Rasterize interpolated P35H coordinates at texel centres in one atlas region."""
    x0, y0, x1, y1 = box
    uv = body['uv']*atlas_size-(x0+.5, y0+.5)
    xyz = np.zeros((y1-y0, x1-x0, 3), dtype='f4')
    # Limit temporary buffers while processing many small UV triangles.
    for offset in range(0, len(faces), 4096):
        f = faces[offset:offset+4096]
        points = uv[f]
        lo = np.ceil(points.min(1)).astype(int)
        hi = np.floor(points.max(1)).astype(int)
        if (lo < 0).any() or (hi >= (x1-x0, y1-y0)).any():
            raise ValueError('Garment outside atlas region')
        w, h = (hi-lo+1).T
        count = w*h
        if count.sum() > 2000000:
            raise ValueError('Oversized UV triangles')
        ids = np.repeat(np.arange(len(f)), count)
        local = np.arange(len(ids))-(np.cumsum(count)-count)[ids]
        col = lo[ids, 0]+local%w[ids]
        row = lo[ids, 1]+local//w[ids]
        a, b, c = points.transpose(1, 0, 2)
        e, g = b-a, c-a
        det = e[:, 0]*g[:, 1]-e[:, 1]*g[:, 0]
        if np.any(abs(det) < 1.e-9):
            raise ValueError('Collapsed garment UV')
        x = col-a[ids, 0]
        y = row-a[ids, 1]
        u = (x*g[ids, 1]-y*g[ids, 0])/det[ids]
        v = (y*e[ids, 0]-x*e[ids, 1])/det[ids]
        live = (u >= 0.) & (v >= 0.) & (u+v <= 1.)
        weights = np.column_stack((1-u[live]-v[live], u[live], v[live]))
        p = body['positions'][f[ids[live]]]
        xyz[row[live], col[live]] = (weights[:, None, :]@p)[:, 0]
    return xyz
