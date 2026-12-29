"""Use unreferenced atlas space for Kasper's arms and hands. Source charts in pixels."""
import numpy as np
from PIL import Image

from KasperCloth import chart_positions, _smooth as ease

SIZE = (2240, 1136)
# Side, hand, original UV origin, destination bounds, isotropic scale.
# The portrait has its own head maps. The vacated full-body face island
# and the unused torso and prop rectangles are available in the Body atlas.
CHARTS = (
    (-1, False, (422, 636), (436, 727, 918, 1118), 4.25),
    ( 1, False, (726, 636), (1644, 624, 2126, 1015), 4.25),
    (-1, True, (1631, 757), (10, 14, 401, 395), 2.7),
    ( 1, True, (1777, 757), (10, 606, 401, 987), 2.7),
)
PAD = 12


def _arm(body):
    return (body['kind'] == 0) & (body['positions'][:, 1] < 1.4)


def layout(body):
    old = body['uv']*SIZE
    out = old.copy()
    skin = _arm(body)
    face = body['triangles']
    still = old[face[~skin[face].any(1)]]
    lo, hi = still.min(1), still.max(1)
    for sign, hand, origin, rect, scale in CHARTS:
        start, stop = np.array(rect).reshape(2, 2)
        overlap = (lo < stop+6).all(1) & (hi > start-6).all(1)
        if overlap.any():
            raise ValueError('Arm chart would cover another part')
        active = skin & (sign*body['positions'][:, 0] > 0) & ((old[:, 0] > 1500) == hand)
        if not active.any() or (active[face].any(1) != active[face].all(1)).any():
            raise ValueError('Unknown arm layout')
        mapped = (old[active]-origin)*scale+start+PAD
        if (mapped < start+10).any() or (mapped > stop-8).any():
            raise ValueError('Arm sheet needs a larger gutter')
        out[active] = mapped
    return dict(body, uv=(out/SIZE).astype(body['uv'].dtype))


def _joint(body, sign):
    mask = _arm(body) & (body['positions'][:, 0]*sign > 0)
    p = body['positions'][mask].astype('f8')*1000.
    arm = body['uv'][mask, 0]*SIZE[0] > 410.
    vertices, weld = np.unique(p, axis=0, return_inverse=True)
    weld = weld.ravel()
    ring = vertices[np.intersect1d(weld[arm], weld[~arm])]
    if len(ring) != 20:
        raise ValueError('Unexpected wrist seam')
    center = ring.mean(0)
    axis = np.linalg.svd(ring-center, full_matrices=False)[2][-1]
    return center, axis*np.sign(axis[1])


def _sample(src, origin, scale, size):
    transform = (1./scale, 0., origin[0]-PAD/scale, 0., 1./scale, origin[1]-PAD/scale)
    return np.asarray(src.transform(size, Image.Transform.AFFINE, transform,
                                    Image.Resampling.BICUBIC), dtype='f4')


def _bleed(values, mask, count=6):
    # Extend colour and tangent normals into the gutter for bilinear filtering
    # and the first mips. Keep texture derivatives inside the original surface.
    for _ in range(count):
        interior = mask.copy()
        for axis in (0, 1):
            for shift in (-1, 1):
                border = ~mask & np.roll(interior, shift, axis)
                values[border] = np.roll(values, shift, axis)[border]
                mask |= border


def _nap(live, distance, rng):
    """Filter short, fine hairs into the albedo along the forearm."""
    dv, du = np.gradient(distance)
    y, x = np.nonzero(live & (rng.random(live.shape) < .052))
    phase = np.arctan2(-dv[y, x], -du[y, x])+rng.normal(.11, .42, len(x))
    span = rng.uniform(2.6, 5.4, len(x))
    amplitude = rng.uniform(.42, 1., len(x))
    result = np.zeros(live.shape, dtype='f4')
    for t in np.linspace(0., 1., 7):
        u = x+t*span*np.cos(phase+.24*t)
        v = y+t*span*np.sin(phase+.24*t)
        i, j = np.floor(u).astype(int), np.floor(v).astype(int)
        for col in (i, i+1):
            for row in (j, j+1):
                coverage = (1-abs(col-u))*(1-abs(row-v))
                np.add.at(result, (row, col), coverage*(1-.74*t)*amplitude)
    return np.minimum(1.25, result)


def finish(body, color, normal):
    if color.size != SIZE or normal.size != SIZE:
        raise ValueError('Unexpected skin atlas')
    skin = _arm(body)
    coords = body['uv']*SIZE
    tri = body['triangles']
    maps = [np.array(color), np.array(normal)]
    for sign, hand, origin, rect, scale in CHARTS:
        x0, y0, x1, y1 = rect
        mask = skin & (coords >= (x0, y0)).all(1) & (coords < (x1, y1)).all(1)
        chart = tri[mask[tri].all(1)]
        xyz = chart_positions(body, chart, rect)*1000.
        live = xyz[:, :, 1] > 0.
        pitch = (2.88 if hand else 6.04)/scale
        if abs(live.sum()/scale**2-(6930 if hand else 5642)) > 90:
            raise ValueError('Arm charts have changed')
        h, w = live.shape
        rgb = _sample(color, origin, scale, (w, h))
        n = _sample(normal, origin, scale, (w, h))/127.5-1.
        center, axis = _joint(body, sign)
        x, y, z = np.moveaxis(xyz, -1, 0)
        # Both discontinuous UV islands now share a common tone at the
        # carpus and sample the same folds in physical space on either side.
        d = (xyz-center)@axis
        join = ease(55., 9., abs(d))
        tint = np.array([205., 144., 125.])+np.sin(x*.074+z*.057)[:, :, None]*[1.1, 1.6, 1.2]
        rgb = rgb*(1.-join[:, :, None])+join[:, :, None]*tint
        n = n*(1.-join[:, :, None])+join[:, :, None]*[0., 0., 1.]

        # Slight capillary colour, a warmer elbow, sparse freckles and
        # follicle groups at the resolution supported by this atlas.
        rng = np.random.default_rng(3580+sign+int(hand)*5)
        def noise(length):
            a = rng.standard_normal((round(h*pitch/length), round(w*pitch/length))).astype('f4')
            return np.asarray(Image.fromarray(a).resize((w, h), Image.Resampling.BICUBIC))
        variation, fine = noise(12.), noise(2.1)
        follicle = np.maximum(0., fine-1.68)
        speck = np.maximum(0., noise(3.)-2.34)
        warm = (np.exp(-((y-1110.)/51.)**2)*ease(65., -5., z)
                +.56*np.exp(-((d+103.)/25.)**2))
        inner = ease(344., 267., abs(x))
        phase = d+8.+.12*(z-center[2])+1.15*np.sin(.085*x)
        lines = (.4+.6*inner)*(np.exp(-(phase/2.1)**2)+.72*np.exp(-((phase+6.)/1.45)**2))
        arm = ease(26., 64., d)*ease(360., 280., d)
        detail = 1.-.96*join
        # Preserve the authored nails and the change from palm to dorsal skin.
        hairs = 0. if hand else _nap(live, d, rng)*arm*ease(270, 341, abs(x))
        rough = detail*(.87*fine+1.1*variation-(1.2+arm)*3.8*follicle-13.*speck-5.7*hairs)
        rgb += rough[:, :, None]*[1., 1.35, 1.24]
        rgb += warm[:, :, None]*[4., -9., -7.]-lines[:, :, None]*[10., 12., 11.]
        bump = (detail*(.016*fine-.048*follicle-.019*speck)-.165*lines)/pitch
        dy, dx = np.gradient(bump)
        inner = live.copy()
        for ax in (0, 1):
            inner &= np.roll(live, 1, ax) & np.roll(live, -1, ax)
        n[:, :, 0] -= dx*inner
        n[:, :, 1] += dy*inner
        n /= np.maximum(.01, np.linalg.norm(n, axis=2, keepdims=True))
        values = np.clip(np.rint(np.concatenate((rgb, 127.5*(n+1.)), axis=2)), 0, 255).astype('u1')
        _bleed(values, live)
        for dst, block in zip(maps, np.split(values, 2, axis=2)):
            dst[y0:y1, x0:x1][live] = block[live]
    return tuple(Image.fromarray(im) for im in maps)
