"""Printed cotton on the standing Kasper garment. Bind coordinates in mm."""
import numpy as np
from PIL import Image

import KasperPrint
from KasperCloth import _smooth as ease, chart_positions, _shirt
from KasperGather import _folds
from KasperMelange import _BOX, _PANELS, _join
from KasperSkin import SIZE, _bleed


_BINDINGS = (1776, 481, 2236, 580)


def _pieces(body):
    f = body['triangles']
    shirt = f[_shirt(body)[f[:, 0]]]
    return shirt[:_PANELS], shirt[_PANELS:]


def layout(body):
    # The old plain tee shares texels between four bindings and the
    # chest. Reserve four separate rows in the gap below the shoe maps.
    _, folds = _pieces(body)
    uv = body['uv'].copy()
    box = np.array(_BINDINGS).reshape(2, 2)
    other = uv[body['triangles'][body['triangles'].max(1) < folds.min()]]*SIZE
    if ((other.min(1) < box[1]+2.).all(1) & (other.max(1) > box[0]-2.).all(1)).any():
        raise ValueError('Overlap in Ramen binding atlas')
    counts = np.array([160*12, 156*7, 288*6, 152*7])*2
    if len(folds) != counts.sum() or folds.max()+1 != len(uv):
        raise ValueError('Unknown turned jersey topology')
    for row, faces in enumerate(np.split(folds, np.cumsum(counts)[:-1])):
        ids = np.unique(faces)
        points = uv[ids].astype(float)
        scaled = (points-points.min(0))/np.ptp(points, axis=0)
        uv[ids] = ((1788., 490.+24.*row)+scaled*[436., 8.])/SIZE
    return dict(body, uv=uv)


def _coordinates(points):
    x, y, z = points.T
    # Follow the gathered fabric: rising under the arms, a little lower
    # in front. The artwork remains readable from the actual actor camera.
    side = abs(x)
    v = y-.00045*x*x+.023*x+2.3*np.sin(.026*x+.011*y)+.36*_folds(x, y, z)
    u = x*(1.+.0000018*x*x)+.018*(y-1365.)
    # The sleeves have their own bands above the two unequal turned cuffs.
    sleeve = ease(248., 280., side)*ease(151., 108., z)*ease(1100., 1160., y)
    cuff = y-1195.-.61*(side-335.)-.040*x-.082*z
    return u, v, sleeve, cuff


def roughness(points):
    x, y, z = points.T
    u, v, sleeve, cuff = _coordinates(points)
    print_area = (1.-sleeve)*ease(1300., 1190., v)*ease(32., 180., z)
    print_area += .43*ease(195., 126., abs(u))*ease(1440., 1420., y)*ease(1280., 1310., y)*ease(90., 162., z)
    return np.rint(220.-29.*print_area+4.*sleeve*ease(14., 0., abs(cuff))).astype('u1')


def printing(points, base, sleeve_mask=None, cuff_distance=None):
    x, y, z = points.T
    u, v, sleeve, cuff = _coordinates(points)
    if sleeve_mask is not None:
        sleeve = sleeve_mask.astype(float)
        cuff = cuff_distance
    sand = np.array([232., 218., 196.])
    yellow = np.array([249., 222., 48.])
    red = np.array([176., 35., 28.])
    rgb = red+ease(1290., 1294., v)[:, None]*(yellow-red)
    rgb += ease(1214., 1210., v)[:, None]*(sand-rgb)
    live = (v < 1206.) & (sleeve < 1.)
    art = KasperPrint.soup(u[live], 1206.-v[live])
    rgb[live] += ease(1206., 1203., v[live])[:, None]*(art-rgb[live])
    KasperPrint.letters(rgb, u, v, ease(100., 141., z))
    stripe = red+ease(84., 88., cuff)[:, None]*(yellow-red)
    stripe += ease(12., 8., cuff)[:, None]*(sand-stripe)
    rgb += sleeve[:, None]*(stripe-rgb)
    # Preserve the existing cotton fibres and stitch shading under dye.
    gain = np.clip(1.+.0038*(base-165.), .73, 1.18)
    return np.clip(rgb*gain[:, None], 0., 255.)


def finish(body, color, normal):
    if any(sheet.size != SIZE or sheet.mode != 'RGB' for sheet in (color, normal)):
        raise ValueError('Unexpected print atlas')
    from KasperHem import _openings
    mapped = layout(body)
    panels, turns = _pieces(mapped)
    xyz = chart_positions(mapped, panels, _BOX)*1000.
    live = xyz[:, :, 1] > 0.
    x0, y0, x1, y1 = _BOX
    rgb, normals = np.array(color), np.array(normal)
    tile = rgb[y0:y1, x0:x1]
    surface = normals[y0:y1, x0:x1]
    patch = np.zeros((*live.shape, 6), 'u1')
    points = xyz[live]
    sleeve = np.nonzero(live)[1]+x0 > 1410
    distance = np.full(len(points), 130.)
    for ring in _openings(dict(body, triangles=panels)):
        if len(ring) == 288:
            continue
        edge = body['positions'][ring]*1000.
        pick = np.flatnonzero(sleeve & (points[:, 0]*edge[0, 0] > 0.))
        for i in range(0, len(pick), 2048):
            ids = pick[i:i+2048]
            delta = points[ids, None]-edge
            distance[ids] = np.sqrt(np.einsum('ijk,ijk->ij', delta, delta).min(1))
    dye = printing(points, tile[live, 1].astype(float), sleeve, distance)
    # Thick printed areas partly fill the knitted relief, preserving
    # the OpenGL green convention of the shared garment importer.
    n = surface[live].astype(float)/127.5-1.
    n[:, :2] *= (.78+.22*ease(191., 219., roughness(points).astype(float)))[:, None]
    n /= np.linalg.norm(n, axis=1, keepdims=True)
    patch[live] = np.rint(np.column_stack((dye, 127.5*(n+1.))))
    _bleed(patch, live, count=7)
    tile[live] = patch[live, :3]
    surface[live] = patch[live, 3:]
    # The four binding strips receive an independent yarn base. Never
    # blend collar, waist or cuff colours back into the chest lettering.
    x0, y0, x1, y1 = _BINDINGS
    xyz = chart_positions(mapped, turns, _BINDINGS)*1000.
    live = xyz[:, :, 1] > 0.
    point = xyz[live]
    row = np.nonzero(live)[0]
    cuff = ((row >= 24) & (row < 48)) | (row >= 72)
    base = 165.+np.random.default_rng(35321).normal(0., 9., len(row))
    rgb[y0:y1, x0:x1][live] = np.rint(printing(point, base, cuff, np.zeros(len(point))))
    normals[y0:y1, x0:x1][live] = [128, 128, 255]
    for array in (rgb, normals):
        _bleed(array[y0:y1, x0:x1], live.copy(), count=7)
    _join(mapped, rgb, normals)
    return Image.fromarray(rgb), Image.fromarray(normals)
