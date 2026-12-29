"""Standalone decoder for the project's packed Kasper portrait, version 2.

Only read the local character JSON. No external template, JS engine, network
or write operations. Use decode('../ppl/kasper_cine.json') from unreal/.
Positions and lengths are in metres in the same bind frame as KasperBody.py.
"""
from base64 import b64decode
import json
from pathlib import Path
import zlib

import numpy as np

_PACKED = 2 * 1024 * 1024
_RAW = 4 * 1024 * 1024
_GROUPS = ('scalp', 'brow', 'lash', 'beard')


def _check(ok, part):
    if not ok:
        raise ValueError('Invalid character head: ' + part)


def _unpack(encoded):
    _check(len(encoded) <= _PACKED, 'archive size')
    outer = json.loads(encoded)
    _check(type(outer) is str, 'expected Base64 envelope')
    compressed = b64decode(outer, validate=True)
    reader = zlib.decompressobj(16 + zlib.MAX_WBITS)
    try:
        data = reader.decompress(compressed, _RAW + 1)
    except zlib.error as exc:
        raise ValueError('Invalid character head: gzip payload') from exc
    _check(len(data) <= _RAW and reader.eof and not reader.unused_data, 'gzip length')
    return json.loads(data)


def _integers(values, length, low, high, label):
    _check(isinstance(values, list) and len(values) == length, label + ' count')
    _check(all(type(x) is int and low <= x <= high for x in values), label)
    return np.asarray(values, dtype='i4')


def _delta(values, length, low, high, label):
    bound = max(abs(low), abs(high), high-low)
    raw = _integers(values, length, -bound, bound, label)
    decoded = np.cumsum(raw, dtype='i8')
    _check(((decoded >= low) & (decoded <= high)).all(), label + ' range')
    return decoded.astype('i4')


def _xyz(rows, count):
    mm100 = np.stack([_delta(v, count, -250000, 250000, 'position') for v in rows], axis=1)
    _check((np.linalg.norm(mm100, axis=1) <= 250000).all(), 'head extent')
    return mm100 / 100000.


def _numbers(values, shape, label):
    x = np.asarray(values)
    _check(x.dtype.kind in 'iuf' and x.shape == shape and np.isfinite(x).all(), label)
    return x.astype('f8')


def _color(x):
    _check(type(x) is str and len(x) == 7 and x[0] == '#' and
           all(c in 'abcdefABCDEF0123456789' for c in x[1:]), 'colour')
    return x


def _subdivide(quads, source):
    """One Catmull-Clark step. Number by source corner, sorted edge, face.

    Process positions and the five bone channels in the same affine space.
    For a boundary vertex use 3/4 of itself and 1/8 of each end neighbour.
    """
    n = len(source)
    _check(np.all(np.diff(np.sort(quads, axis=1), axis=1) > 0), 'repeated corner')
    a = quads.ravel()
    b = np.roll(quads, -1, axis=1).ravel()
    # Sorting by unordered pair is part of the source format (AO order).
    keys = np.minimum(a, b)*n + np.maximum(a, b)
    ids, inv, counts = np.unique(keys, return_inverse=True, return_counts=True)
    _check((counts <= 2).all() and np.unique(a*n+b).size == a.size, 'edge winding')
    left, right = np.divmod(ids, n)
    boundary = counts == 1
    degree = np.bincount(a, minlength=n)
    ends = np.concatenate([left[boundary], right[boundary]])
    open_degree = np.bincount(ends, minlength=n)
    _check(np.isin(open_degree, [0, 2]).all() and
           np.all(degree >= np.where(open_degree, 1, 3)), 'vertex fan')
    # Keep the first encounter order per row when combining corner
    # contributions. The P35H exporter rounds each weight sum to float32,
    # so adding the same coefficients in a different order can move 1 byte.
    rows, cols, factors = [], [], []

    def add(r, c, x):
        rows.append(r)
        cols.append(c)
        factors.append(np.broadcast_to(x, r.shape))

    interior = open_degree == 0
    nodes = np.arange(n)
    add(nodes, nodes, np.where(interior, (degree-3)/degree, .75))
    # Each incident face point contributes four equal terms.
    corners = np.repeat(a, 4)
    source_faces = np.repeat(quads, 4, axis=0).ravel()
    mask = interior[corners]
    add(corners[mask], source_faces[mask], .25/degree[corners[mask]]**2)
    for u, v in ((left, right), (right, left)):
        use = interior[u]
        factor = 1./degree[u[use]]**2
        add(u[use], u[use], factor)
        add(u[use], v[use], factor)
    pairs = np.stack((left[boundary], right[boundary]), axis=1)
    add(pairs.ravel(), pairs[:, ::-1].ravel(), .125)

    # Edge points use the two endpoints and, in the interior, two faces.
    edges = n + np.arange(len(ids))
    endpoint = np.where(boundary, .5, .25)
    add(edges, left, endpoint)
    add(edges, right, endpoint)
    incident = np.repeat(inv, 4)
    mask = ~boundary[incident]
    add(n+incident[mask], source_faces[mask], .0625)
    add(n+len(ids)+np.repeat(np.arange(len(quads)), 4), a, .25)

    code = np.concatenate(rows)*n + np.concatenate(cols)
    pairs, first, groups = np.unique(code, return_index=True, return_inverse=True)
    order = np.argsort(first)
    factors = np.bincount(groups, weights=np.concatenate(factors))[order].astype('f4')
    target, origin = np.divmod(pairs[order], n)
    length = n + len(ids) + len(quads)
    _check(np.allclose(np.bincount(target, weights=factors), 1., rtol=1.e-6),
           'subdivision weights')
    position = np.zeros((length, 3), dtype='f8')
    skin = np.zeros((length, source.shape[1]-3), dtype='f4')
    np.add.at(position, target, source[origin, :3] * factors[:, None])
    np.add.at(skin, target, source[origin, 3:] * factors[:, None])
    split = np.empty((len(quads), 4, 4), dtype='i4')
    split[:, :, 0] = quads
    split[:, :, 1] = n + inv.reshape(-1, 4)
    split[:, :, 2] = n + len(ids) + np.arange(len(quads))[:, None]
    split[:, :, 3] = np.roll(split[:, :, 1], 1, axis=1)
    return np.column_stack((position, skin)), split.reshape(-1, 4)


def _atlas(tex, bounds):
    # The P35H layout reserves the last 3/16 for the two islands off the
    # main face, including the neck. Match the single-precision UV stages.
    x0, x1, y0, y1 = bounds
    x = ((tex[:, 0].astype('f8')-x0)/(x1-x0)).astype('f4').astype('f8')
    y = ((y1-1.+tex[:, 1].astype('f8'))/(y1-y0)).astype('f4').astype('f8')
    u, v = .64 + .36*x, .17 + .70*(1.-y)
    band = np.where(u < .2, (v-.36)/.104, v/.20)
    atlas_u = np.where(u < .6, .005+.99*np.clip(u/.55, 0., 1.), np.clip(x, .002, .998))
    atlas_v = np.where(u < .6, .8145+.1835*np.clip(band, 0., 1.),
                       np.clip(.8125*(1.-y), .001, .8115))
    return np.column_stack((atlas_u, atlas_v)).astype('<f4')


def _split_uv(source, faces, count):
    # Face-varying data stays linear even when positions are smoothed.
    corners = np.empty((len(source), 4, 4, 2), dtype='f4')
    corners[:, :, 0] = source
    corners[:, :, 1] = .5*(source + np.roll(source, -1, axis=1))
    corners[:, :, 2] = source.mean(axis=1, keepdims=True)
    corners[:, :, 3] = np.roll(corners[:, :, 1], 1, axis=1)
    uv = corners.reshape(-1, 2)
    rounded = np.floor(uv*16384 + .5).astype('i8')
    ids = (faces.ravel().astype('i8')*16385 + rounded[:, 0])*16385 + rounded[:, 1]
    _, first, back = np.unique(ids, return_index=True, return_inverse=True)
    _check(len(first) == count, 'UV seam count')
    order = np.argsort(first)
    reverse = np.empty(len(order), dtype='i4')
    reverse[order] = np.arange(len(order))
    representative = first[order]
    quads = reverse[back].reshape(-1, 4)
    triangles = quads[:, [0, 1, 2, 0, 2, 3]].reshape(-1, 3)
    return faces.ravel()[representative], uv[representative], np.ascontiguousarray(triangles)


def _links(data, n):
    indices = _integers(data[8], 3*n, 0, 24, 'joint')
    weights = _integers(data[9], 3*n, 0, 255, 'weight')
    _check((weights.reshape(-1, 3).sum(axis=1) == 255).all(), 'weight sum')
    bones = list(dict.fromkeys([4, 3, 2, *indices[weights > 0].tolist()]))
    _check(4 <= len(bones) <= 6, 'face joint count')
    remap = np.zeros(25, dtype='i4')
    remap[bones] = np.arange(len(bones))
    result = np.zeros((n, len(bones)), dtype='f4')
    np.add.at(result, (np.repeat(np.arange(n), 3), remap[indices]), weights/255.)
    return np.array(bones, dtype='u1'), result


def _pack_weights(full, bones):
    order = np.argsort(-full, kind='stable', axis=1)[:, :4]
    weights = np.take_along_axis(full, order, axis=1)
    weights = (weights/weights.sum(axis=1, keepdims=True)).astype('f4')
    packed = np.floor(weights.astype('f8')*255+.5).astype('i4')
    packed[np.arange(len(full)), packed.argmax(axis=1)] += 255 - packed.sum(axis=1)
    _check(((packed >= 0) & (packed <= 255)).all(), 'skin encoding')
    return bones[order], packed.astype('u1')


def _normals(xyz, quads):
    a, b, c, d = xyz[quads].transpose(1, 0, 2)
    area = np.cross(c-a, d-b)
    accum = np.zeros_like(xyz)
    np.add.at(accum, quads.ravel(), np.repeat(area, 4, axis=0))
    length = np.linalg.norm(accum, axis=1)
    _check((length > 1.e-14).all(), 'collapsed face normal')
    return (accum/length[:, None]).astype('f4')


def _eyes(h):
    v = _numbers(h.get('e'), (2, 5), 'eye metadata')*.001
    _check(v[0, 0] > 0 > v[1, 0] and ((v[:, 1] >= 1.5) & (v[:, 1] < 1.8)).all()
           and np.all((v[:, 3] > .008) & (v[:, 3] < .022))
           and (np.linalg.norm(v[:, :3], axis=1) < 1.8).all(), 'eye bounds')
    return dict(centers=v[:, :3].astype('f4'), radii=v[:, 3].astype('f4'),
                front_z=v[:, 4].astype('f4'), iris=_color(h.get('iris')))


def _solid(rows, counts):
    n, count = _integers(counts, 2, 1, 100000, 'mouth counts')
    _check(count % 3 == 0, 'mouth triangles')
    return dict(positions=_xyz(rows[:3], n).astype('f4'),
                colors=_integers(rows[3], n*3, 0, 255, 'solid RGB').reshape(-1, 3).astype('u1'),
                jaw=(_integers(rows[4], n, 0, 100, 'jaw weight')*.01).astype('f4'),
                triangles=_delta(rows[5], count, 0, n-1, 'mouth index').reshape(-1, 3))


def _hair(rows, count, triangles, colors):
    _check(type(count) is int and 0 < count <= 80000, 'hair count')
    # Packed hair indices first cover every 0-1-2 half, then every 0-2-3.
    raw = _delta(rows[0], count, 0, len(triangles)-1, 'hair triangle')
    second, quad = np.divmod(raw, len(triangles)//2)
    u, v = [_integers(x, count, 0, 250, 'hair barycentric') for x in rows[1:3]]
    _check((u+v <= 250).all(), 'hair extrapolation')
    bary = np.column_stack((250-u-v, u, v))/250.
    direction = _integers(rows[3], count*3, -100, 100, 'strand vector').reshape(-1, 3)
    length = np.linalg.norm(direction, axis=1)
    _check((abs(length-100) < 2.).all(), 'strand direction')
    _check(type(colors) is list and len(colors) == 2, 'strand colour pair')
    return dict(triangle=(quad*2+second).astype('i4'), barycentric=bary.astype('f4'),
                direction=(direction/length[:, None]).astype('f4'),
                length=(_integers(rows[4], count, 0, 1500, 'length')*.0001).astype('f4'),
                tint=(_integers(rows[5], count, 0, 100, 'shade')*.01).astype('f4'),
                colors=tuple(_color(c) for c in colors))


def _decode(data, expression):
    _check(isinstance(data, list) and len(data) >= 14 and isinstance(data[0], dict), 'header')
    h = data[0]
    n, m, uv_count, size = [h.get(k) for k in ('n', 'q', 'uv', 'uvn')]
    _check(h.get('v') == 2 and not h.get('poly') and
           all(type(v) is int and 0 < v <= 8192 for v in (n, m, uv_count))
           and type(size) is int and n <= size <= 8*m, 'v2 short-hair profile')
    controls = h.get('c')
    _check(isinstance(controls, list) and 1 <= len(controls) <= 64 and
           all(type(s) is str and s.isidentifier() for s in controls) and
           len(set(controls)) == len(controls), 'expression names')
    _check(len(data) == 14+2*len(controls)+12+6*len(_GROUPS), 'section count')
    _check(isinstance(expression, dict) and all(k in controls and type(v) in (int, float)
           and -1. <= v <= 1. for k, v in expression.items()), 'expression')
    _check(isinstance(h.get('hair'), dict) and tuple(h['hair']) == _GROUPS
           and isinstance(h.get('hc'), dict), 'strand groups')
    _check(h.get('bx') == [.64, 1., .17, .87], 'head atlas')
    base = _xyz(data[1:4], n)
    q = np.stack([_delta(x, m, 0, n-1, 'face index') for x in data[4:8]], axis=1)
    bones, links = _links(data, n)
    coords = np.stack([_delta(x, uv_count, 0, 65535, 'UV') for x in data[10:12]], axis=1)
    seams = _delta(data[12], 4*m, 0, uv_count-1, 'UV index').reshape(-1, 4)
    morphs = {}
    at = 14
    for name in controls:
        raw = data[at]
        _check(type(raw) is list and len(raw) <= n, 'control count')
        ids = _delta(raw, len(raw), 0, n-1, 'control vertex')
        _check((np.diff(ids) > 0).all(), 'control order')
        delta = _integers(data[at+1], 3*len(ids), -5000, 5000, 'control vector')
        delta = delta.reshape(-1, 3)*.00001
        morphs[name] = (ids, delta.astype('f4'))
        if name in expression:
            base[ids] += expression[name]*delta
        at += 2

    values, quads = _subdivide(q, np.column_stack((base, links)))
    ao = _integers(data[13], len(values), 0, 255, 'occlusion')
    rv, tex, triangles = _split_uv(coords[seams]/65535., quads, size)
    xyz = values[:, :3]
    positions = xyz[rv].astype('<f4')
    normals = _normals(xyz, quads)[rv]
    joints, weights = _pack_weights(values[rv, 3:], bones)
    uv = _atlas(tex, h['bx'])
    # Keep the complete, untrimmed layout for tangents on clamped islands.
    source_uv = tex.copy()
    source_uv[:, 1] = 1. - source_uv[:, 1]
    _check((np.linalg.norm(positions, axis=1) <= 2.5).all(), 'face bounds')
    solids = {}
    for name in ('teeth', 'tongue'):
        solids[name] = _solid(data[at:at+6], h.get(name))
        at += 6
    hair = {}
    for name in _GROUPS:
        hair[name] = _hair(data[at:at+6], h['hair'][name], triangles, h['hc'].get(name))
        at += 6
    return dict(positions=positions, normals=normals, uv=uv, joints=joints,
                weights=weights, triangles=triangles, ao=ao[rv].astype('u1'),
                source_vertex=rv, source_uv=source_uv, eyes=_eyes(h), hair=hair, solids=solids, morphs=morphs,
                face_region=_numbers(h.get('fu'), (4,), 'face bounds'),
                head_region=np.array(h['bx']), cut=_numbers(h.get('cut'), (2,), 'neck cut'))


def decode(path, expression=None):
    """Evaluate the source cage at neutral or e.g. {'blinkL': 1, 'blinkR': 1}.

    The mesh uses compact P35H indices. Each hair.group['triangle'] selects
    a row in triangles, 'barycentric' holds its three weights. Morph keys
    address the original cage, not the final UV-split vertices. The mouth
    shapes are unrefined source meshes. No dynamic eyelid fitting is applied.
    """
    with Path(path).open('rb') as f:
        return _decode(_unpack(f.read(_PACKED+1)), {} if expression is None else expression)


def portrait(head):
    """Soften the lower cheek and chin transition, keeping eyes, ears and collar fixed."""
    def fade(a, b, x):
        value = np.clip((x-a)/(b-a), 0., 1.)
        return value*value*(3-2*value)

    ids = head['source_vertex']
    first = np.unique(ids, return_index=True)[1]
    raw = head['positions'][first].astype('f8')*1000.
    x, y, z = raw.T
    # Offset the recessed floor of the fold, without pulling down the lips.
    # These are modelling choices in mm rather than measured facial depths.
    lower = fade(1483, 1523, y)*fade(1580, 1547, y)*fade(88, 32, abs(x))*fade(52, 108, z)
    cheek = fade(1501, 1560, y)*fade(1640, 1598, y)*fade(39, 99, abs(x))
    point = raw.copy()
    point[:, 2] += lower*(7.+16.*fade(159, 116, z)) + 4.2*cheek*fade(32, 96, z)
    point[:, 0] += np.sign(x)*(7.4*cheek+2.*lower*fade(5, 47, abs(x)))
    q = ids[head['triangles'].reshape(-1, 6)[:, [0, 1, 2, 5]]]
    source = raw[q]
    result = point[q]
    def area(a):
        return np.cross(a[:, 2]-a[:, 0], a[:, 3]-a[:, 1])
    if (np.sum(area(source)*area(result), axis=1) <= 0).any():
        raise ValueError('Inverted cheek surface')
    normals = head['normals'].copy()
    active = np.zeros(len(raw), dtype=bool)
    active[q[(raw[q] != point[q]).any(axis=(1, 2))]] = True
    normals[active[ids]] = _normals(point, q)[ids[active[ids]]]
    # The original bake has a very deep contact shadow under the goatee.
    ao = head['ao'].astype(float)
    ao += .68*lower[ids]*(255-ao)
    return dict(head, positions=(point[ids]*.001).astype('f4'), normals=normals, ao=ao.round().astype('u1'))
