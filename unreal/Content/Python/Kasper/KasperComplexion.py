"""Kasper face charts. Coordinates in the posed mesh, millimetres, +Y up."""
import numpy as np
from PIL import Image

from KasperCloth import chart_positions, _smooth as ease
from KasperSkin import _bleed

SIZE = (2048, 4096)


def layout(head):
    # The old face atlas clipped the inside of the lips to one texture row.
    # Preserve the separate source chart between the eyelids and the neck.
    uv = head['uv'].copy()
    original = head['source_uv']
    oral = original[:, 1] > .86
    if oral.sum() != 1687 or (oral[head['triangles']].any(1) != oral[head['triangles']].all(1)).any():
        raise ValueError('Unknown Kasper mouth chart')
    low = original[oral].min(0)
    norm = (original[oral]-low)/(original[oral].max(0)-low)
    uv[oral] = (.295, .975)+norm*(.118, -.147)
    return dict(head, uv=uv)


def _write(maps, box, rgb, normal, response):
    x, y, u, v = box
    for i, patch in enumerate((rgb, normal, response)):
        src = Image.fromarray(np.clip(np.rint(patch), 0, 255).astype('u1'))
        if i == 2:
            src = src.resize(((u-x)//2, (v-y)//2), Image.Resampling.BOX)
        maps[i].paste(src, (x//2, y//2) if i == 2 else (x, y))


def _tissue(maps, box, oral):
    # Moist lip lining and conjunctiva, outside the dry-skin maps.
    x, y, u, v = box
    h, w = v-y, u-x
    r = np.random.default_rng(3535+int(oral))
    tone = r.standard_normal((h//12, w//8)).astype('f4')
    soft = np.asarray(Image.fromarray(tone).resize((w, h), Image.Resampling.BICUBIC))
    rgb = (np.array([133., 69., 62.]) if oral else np.array([187., 123., 112.]))
    color = rgb+soft[:, :, None]*[3.1, 2.0, 1.8]
    normal = np.broadcast_to([128., 128., 255.], color.shape)
    response = np.broadcast_to([102., 222., 0.] if oral else [91., 238., 0.], color.shape)
    _write(maps, box, color, normal, response)


def _surface(head, maps, faces, throat):
    # Work only on the visible face and neck, so the hair cap, ears and
    # authored hairline carry their original colour. Use even image bounds
    # for the half-size packed response map.
    points = head['uv'][faces]*SIZE
    low = 2*np.floor(points.min((0, 1))/2).astype(int)-6
    high = 2*np.ceil(points.max((0, 1))/2).astype(int)+6
    box = tuple(np.r_[low, high])
    w, h = high-low
    xyz = chart_positions(head, faces, box, SIZE)*1000.
    x, y, z = np.moveaxis(xyz, -1, 0)
    side = abs(x)
    live = y > 0
    rng = np.random.default_rng(359+int(throat))

    def variation(scale):
        sample = rng.standard_normal((h//scale, w//scale)).astype('f4')
        return np.asarray(Image.fromarray(sample).resize((w, h), Image.Resampling.BICUBIC))

    if throat:
        rgb = np.full(xyz.shape, (210., 151., 131.), dtype='f4')
        n = np.full_like(rgb, [0., 0., 1.])
        packed = np.full_like(rgb, [141., 241., 3.])
        mask = live.astype('f4')
    else:
        rgb, n = [np.array(m.crop(box), dtype='f4') for m in maps[:2]]
        n = n/127.5-1.
        packed = np.array(maps[2].crop(tuple(np.array(box)//2)).resize((w, h)), dtype='f4')
        mask = ease(78., 124., z)*ease(1701., 1671., y)*live

    # Use the same pigment field on the two sides of the jaw/neck UV cut.
    # The old neck strip repeated one mirrored forehead patch eighteen times.
    flush = (ease(25., 55., side)*ease(109., 70., side)*np.exp(-((y-1620.)/38.)**2)
             +.5*ease(17., 5., side)*np.exp(-((y-1625.)/13.)**2))
    fold = ease(82., 24., side)*np.exp(-((y-1539.)/20.)**2)
    lip = ease(32., 16., side)*ease(157., 161., z)*np.exp(-((y-1596.)/7.)**2)
    beard = (ease(1501., 1543., y)*ease(1642., 1587., y)*ease(68., 123., z)
             *ease(119., 57., side)*(1.-lip))
    chin = ease(43., 18., side)*np.exp(-((y-1552.)/22.)**2)*beard
    grain = variation(2 if throat else 3)
    tone = variation(23)
    flecks = np.maximum(0., variation(2 if throat else 4)-2.16)
    pores = rng.standard_normal((h, w)).astype('f4')
    field = np.sin(.091*x+.127*z+.045*y)+.61*np.sin(.18*x-.147*y+.11*z)
    if not throat:
        blend = np.maximum(ease(1588., 1556., y), ease(58., 87., side)*ease(1645., 1611., y))*mask
        rgb += blend[:, :, None]*([210., 151., 131.]-rgb)
    # Pores and follicles are resolved in the diffuse map and normal field.
    # Fade the short stubble at the centre, where the ribbon beard takes over.
    pitch = .66 if throat else .26
    density = rng.random((h, w), dtype='f4')
    roots = (density < (.062*beard+.025*chin)*pitch/.66).astype('f4')
    roots *= rng.uniform(.31, 1.1, size=(h, w)).astype('f4')
    if not throat:
        roots = np.maximum(roots, .84*np.roll(roots, 1, 1))
        roots = np.maximum(roots, .44*np.roll(roots, 1, 0))
    beard_shade = 5.6*beard+11.*chin+3.*fold
    fine = .85*grain+1.22*pores-12.*flecks-49.*roots
    change = field+fine+1.31*tone-beard_shade
    rgb += (mask*change)[:, :, None]*[1., .99, .94]
    rgb += (mask*flush)[:, :, None]*[4., -5.5, -4.2]
    rgb += (mask*lip)[:, :, None]*[5., 2., 1.]
    relief = (.009*pores+.013*grain-.048*roots-.006*flecks)/pitch
    dy, dx = np.gradient(relief)
    n[:, :, 0] -= mask*dx
    n[:, :, 1] += mask*dy
    import KasperDermis
    KasperDermis.apply(xyz, rgb, n, packed)
    if not throat:
        import KasperVermilion
        import KasperWaterline
        KasperVermilion.apply(xyz, rgb, n, packed)
        KasperWaterline.apply(xyz, rgb, n, packed, head)
    n /= np.maximum(.01, np.linalg.norm(n, axis=2, keepdims=True))
    packed[:, :, 0] += mask*(5.*grain+7.*beard-22.*lip-7.*flush)
    values = np.concatenate((rgb, 127.5*(n+1.), packed), axis=2)
    if throat:
        _bleed(values, live, 5)
    rgb, normal, packed = np.split(values, 3, axis=2)
    _write(maps, box, rgb, normal, packed)


def finish(head, maps):
    if tuple(im.size for im in maps) != (SIZE, SIZE, (1024, 2048)):
        raise ValueError('Unexpected face maps')
    _tissue(maps, (32, 3360, 584, 4032), False)
    _tissue(maps, (590, 3360, 864, 4032), True)
    t = head['triangles']
    uv = head['uv']
    p = head['positions']
    cheek = (uv[:, 1] < .80) & (p[:, 2] > .071) & (p[:, 1] < 1.711)
    neck = (uv[:, 1] > .82) & (uv[:, 0] > .42)
    _surface(head, maps, t[cheek[t].any(1)], False)
    _surface(head, maps, t[neck[t].all(1)], True)
    _join(head, maps)


def _join(head, maps):
    # Derive the split from the actual source indices. Match the base colour,
    # roughness and tangent-space relief along both copies of its 96 edges.
    src, uv, tri = (head[k] for k in ('source_vertex', 'uv', 'triangles'))
    jaw = uv[:, 1] < .80
    neck = (uv[:, 1] > .82) & (uv[:, 0] > .42)
    shared = np.intersect1d(src[jaw], src[neck])
    if len(shared) != 96:
        raise ValueError('Unexpected Kasper neck seam')
    edges = np.column_stack((tri.ravel(), np.roll(tri, 1, 1).ravel()))
    e = edges[np.isin(src[edges], shared).all(1)]
    targets = ([205., 146., 127.], [128., 128., 255.], [140., 240., 3.])
    for island, radius in ((jaw, 22.), (neck, 11.)):
        pairs, count = np.unique(np.sort(e[island[e].all(1)], axis=1), axis=0, return_counts=True)
        segments = uv[pairs[count == 1]]*SIZE
        if len(segments) != 96:
            raise ValueError('Incomplete Kasper seam')
        for m, value in zip(maps, targets):
            factor = m.width/SIZE[0]
            pad = radius*factor
            # One blend per texel even at sharp turns and UV splits.
            strength = np.zeros((m.height, m.width), dtype='f4')
            for a, b in segments*factor-.5:
                left, top = np.maximum(0, np.floor(np.minimum(a, b)-pad).astype(int))
                right, end = np.minimum(m.size, np.ceil(np.maximum(a, b)+pad).astype(int))
                y, x = np.ogrid[top:end, left:right]
                v = b-a
                t = np.clip(((x-a[0])*v[0]+(y-a[1])*v[1])/np.dot(v, v), 0., 1.)
                dist = np.hypot(x-a[0]-t*v[0], y-a[1]-t*v[1])
                region = strength[top:end, left:right]
                np.maximum(region, ease(pad, .45, dist), out=region)
            row, col = np.nonzero(strength)
            image = np.array(m)
            old = image[row, col].astype('f4')
            image[row, col] = np.rint(old+strength[row, col, None]*(value-old))
            m.paste(Image.fromarray(image))
