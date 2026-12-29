"""Read the project's full-res character arrays for a UE P35H body layer.

Run from unreal/. The source is read-only. Coordinates are metres in bind
space (X,Y,Z), before the UE axis conversion in PosadkaRig. UV, bone IDs and
byte weights use the conventions of the existing hero.rig.
"""
import json
from pathlib import Path

import numpy as np


def _check(condition, what):
    if not condition:
        raise ValueError('Invalid character body: ' + what)


def _int_array(values, size, low, high, what):
    _check(isinstance(values, list) and len(values) == size, what + ' count')
    # Validate before conversion: narrowing must not hide out-of-range data.
    _check(all(type(i) is int and low <= i <= high for i in values), what)
    return np.asarray(values, dtype=np.int64)


def _body(data, cut):
    _check(isinstance(data, list) and len(data) >= 21, 'full LOD arrays')
    h = data[0]
    _check(isinstance(h, dict), 'header')
    n = h.get('n')
    _check(type(n) is int and 0 < n <= 65536, 'vertex count')
    _check(h.get('ps') == 8000 and h.get('us') == 16383, 'quantization')
    _check(isinstance(h.get('l'), list) and len(h['l']) == 3, 'LOD counts')
    _check(type(cut) in (float, int) and 1.3 <= cut <= 1.6, 'neck cut in metres')

    def channel(i, low, high, name):
        return _int_array(data[i], n, low, high, name)

    def delta(i, scale, low, high):
        v = np.cumsum(channel(i, low-high, high-low, 'coordinate deltas'))
        _check(v.min() >= low and v.max() <= high, 'coordinate domain')
        return (v / scale).astype('<f4')

    p = np.stack([delta(i, h['ps'], -32768, 32767) for i in (1, 2, 3)], axis=1)
    _check((np.linalg.norm(p, axis=1) <= 2.5).all(), 'bind position')
    uv = np.stack([delta(i, h['us'], 0, h['us']) for i in (4, 5)], axis=1)
    uv[:, 1] = 1. - uv[:, 1]
    joints = np.stack([channel(i, 0, 24, 'joint') for i in range(6, 10)], axis=1)
    tail = np.stack([channel(i, 0, 255, 'weight') for i in range(10, 13)], axis=1)
    first = 255 - tail.sum(axis=1)
    _check((first >= 0).all(), 'weight sum')
    weights = np.column_stack((first, tail))
    material = channel(13, 0, 255, 'material')
    kind = material % 16
    _check((kind <= 6).all(), 'surface kind')
    weld = np.arange(n) - channel(14, 0, n-1, 'weld')
    _check((weld >= 0).all() and np.array_equal(weld[weld], weld), 'weld references')
    _check(np.array_equal(material, material[weld]) and np.array_equal(p, p[weld]),
           'weld crosses a surface or position')
    for i in range(15, 18):
        channel(i, -128, 127, 'blink')
    for level, length in enumerate(h['l']):
        _check(type(length) is int and 0 < length <= n*12 and length % 3 == 0,
               'triangle index count')
        indices = np.cumsum(_int_array(data[18+level], length, 1-n, n-1, 'index deltas'))
        _check(indices.min() >= 0 and indices.max() < n, 'triangle index')
        if level == 0:
            lod = indices.reshape(-1, 3)

    # Keep triangles straddling the neck. Hair and old eye geometry must
    # disappear with the old head, including the four collapsed lip faces.
    neck = (((joints == 3) | (joints == 4)) & (weights > 0)).any(axis=1)
    head = (kind == 3) | (kind == 4) | ((kind == 0) & neck & (p[:, 1] > cut))
    keep = ~head[lod].all(axis=1)
    _check(keep.any() and not keep.all(), 'neck split')
    # Match the original area-weighted normals, including faces touching
    # the neck seam. Only source welds can share normals across UV islands.
    # Face math uses doubles. Each accumulation rounds to float32 in order.
    points = p[lod].astype(np.float64)
    face = np.cross(points[:, 1]-points[:, 0], points[:, 2]-points[:, 0])
    _check((np.linalg.norm(face[keep], axis=1) > 1.e-12).all(), 'collapsed body triangle')
    sums = np.zeros_like(p)
    np.add.at(sums, weld[lod].ravel(), np.repeat(face, 3, axis=0))

    kept = lod[keep]
    _check((material[kept] == material[kept[:, :1]]).all(), 'mixed materials')
    tex = uv[kept].astype(np.float64)
    a, b = tex[:, 1]-tex[:, 0], tex[:, 2]-tex[:, 0]
    _check((np.abs(a[:, 0]*b[:, 1]-a[:, 1]*b[:, 0]) > 1.e-13).all(), 'singular UV')
    # Stable first encounter order, dropping unused vertices from coarser LODs.
    flat = kept.ravel()
    _, first_use = np.unique(flat, return_index=True)
    ids = flat[np.sort(first_use)]
    compact = np.full(n, -1, dtype='<i4')
    compact[ids] = np.arange(len(ids))

    def normalize(v):
        xyz = v.astype(np.float64)
        length = np.linalg.norm(xyz, axis=1)
        _check((length > 1.e-12).all(), 'zero normal')
        return (xyz / length[:, None]).astype('<f4')

    # The existing exporter normalizes again while calculating tangents.
    normals = normalize(normalize(sums[weld[ids]]))
    return dict(positions=p[ids], normals=normals, uv=uv[ids],
                joints=joints[ids].astype('u1'), weights=weights[ids].astype('u1'),
                kind=kind[ids].astype('u1'), triangles=compact[kept])


def decode(path, cut=1.4729):
    """Read one full-res JSON, returning compact arrays for the body alone."""
    with Path(path).open('rb') as stream:
        raw = stream.read(8*1024*1024 + 1)
    _check(len(raw) <= 8*1024*1024, 'file length')
    return _body(json.loads(raw), cut)
