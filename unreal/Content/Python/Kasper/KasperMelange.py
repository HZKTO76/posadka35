"""Heathered cotton for Kasper's grey tee. Units in mm on the fitted garment."""
import numpy as np
from PIL import Image

from KasperCloth import _shirt, _smooth as ease, chart_positions
from KasperDrape import _cover
from KasperGather import _folds
from KasperHem import _openings
from KasperSkin import SIZE, _bleed

_BOX = (410, 0, 1770, 586)
_PANELS = 85616


def _charts(body):
    # Collar, cuffs and waist intentionally reuse texels of the four cut
    # pieces. Give priority to the outer cloth everywhere they overlap.
    active = _shirt(body)
    tri = body['triangles']
    selected = active[tri]
    if (selected.any(1) != selected.all(1)).any():
        raise ValueError('Mixed jersey faces')
    other = (body['uv']*SIZE)[tri[~selected[:, 0]]]
    lo, hi = np.array(_BOX).reshape(2, 2)
    if ((other.min(1) < hi+1.).all(1) & (other.max(1) > lo-1.).all(1)).any():
        raise ValueError('Foreign chart in jersey atlas')
    faces = tri[selected[:, 0]]
    if len(faces) != 97224:
        raise ValueError('Unknown Kasper jersey topology')
    panels = faces[:_PANELS]
    xyz = chart_positions(body, panels, _BOX)*1000.
    edge = chart_positions(body, faces[_PANELS:], _BOX)*1000.
    patch = xyz[:, :, 1] == 0.
    xyz[patch] = edge[patch]
    return panels, xyz


def _yarn(x, row, z, length, pitch, rng):
    # Interpolate a stationary dye field in rest space. A run of blended
    # yarn continues around the torso, even across separate UV islands.
    ix = np.floor(x/length).astype('i4')
    iy = np.floor(row/pitch).astype('i4')
    iz = np.floor(z/length).astype('i4')
    a, b, c = x/length-ix, row/pitch-iy, z/length-iz
    table = rng.standard_normal(262144).astype('f4')
    start = ix+263*iy+15511*iz

    def mix(i):
        return (1.-a)*table[i % len(table)]+a*table[(i+1) % len(table)]

    def band(i):
        return (1.-b)*mix(i)+b*mix(i+263)

    return (1.-c)*band(start)+c*band(start+15511)


def _stitch(body, panels, points):
    x, y, z = points.T
    # The drape pass already follows both cuff turns. Complete the double
    # needle seam on the longer waist and around the neckline.
    relief, thread = np.zeros((2, len(points)), 'f4')
    waist = next(r for r in _openings(dict(body, triangles=panels)) if len(r) == 288)
    collar = body['triangles'][_shirt(body)[body['triangles'][:, 0]]][_PANELS:_PANELS+320:2, 0]
    for ring in (waist, collar):
        rim = body['positions'][ring]*1000.
        near = ((points > rim.min(0)-42.) & (points < rim.max(0)+42.)).all(1)
        relief[near], thread[near] = _cover(points[near], rim)
    # Fine overlock following KasperShirt's seam between sleeve and body.
    seam = abs(x)-249.-.10*(y-1390.)+.00054*(y-1390.)**2
    tape = ease(1265., 1307., y)
    cord = np.exp(-((abs(seam)-4.3)/1.6)**2)*tape
    stitch = cord*(.72+.28*np.cos(1.29*(y-.59*z)))
    groove = np.exp(-(seam/2.15)**2)*tape
    return relief+.17*stitch-.12*groove, thread+.11*stitch-.085*groove


def _edges(body):
    # Find geometric edges shared by two independent UV islands, matching
    # both ends in the same direction. Include the four folded bindings.
    f = body['triangles']
    f = f[_shirt(body)[f[:, 0]]]
    edges = np.column_stack((f.ravel(), np.roll(f, -1, 1).ravel()))
    pairs, count = np.unique(np.sort(edges, axis=1), axis=0, return_counts=True)
    rim = pairs[count == 1]
    weld = np.unique(body['positions'], axis=0, return_inverse=True)[1].ravel()
    ordered = np.take_along_axis(rim, np.argsort(weld[rim]), axis=1)
    _, group, count = np.unique(weld[ordered], axis=0, return_inverse=True, return_counts=True)
    group = group.ravel()
    rank = np.argsort(group)
    matched = ordered[rank[count[group[rank]] == 2]].reshape(-1, 2, 2)
    return body['uv'][matched]*SIZE


def _join(body, rgb, normals):
    # At a cut, the same run of yarn lands at different sub-texel phases.
    # Match the bilinearly filtered colours along each pair of edges. Work
    # on the four contributing texels only, including those in the gutter.
    a, b = _edges(body).transpose(2, 0, 1, 3)
    # The longest split edge spans 11.08 texels. Oversample its bilinear
    # footprint and damp smaller residuals without blurring nearby runs.
    t = np.linspace(0., 1., 17)
    xy = (a[:, None]+t[:, None, None]*(b-a)[:, None]).reshape(-1, 2, 2)-.5
    left = np.floor(xy).astype(int)
    x, y = (xy-left).transpose(2, 0, 1)
    w = SIZE[0]
    indices = (left[:, :, 1]*w+left[:, :, 0])[:, :, None]+[0, 1, w, w+1]
    weights = np.stack(((1.-x)*(1.-y), x*(1.-y), (1.-x)*y, x*y), axis=2)
    pixels, index = np.unique(indices, return_inverse=True)
    index = index.reshape(indices.shape)
    total = np.bincount(index.ravel(), weights.ravel())
    values = rgb.reshape(-1, 3)[pixels].astype(float)
    for _ in range(25):
        current = (values[index]*weights[:, :, :, None]).sum(2)
        error = current.mean(1, keepdims=True)-current
        delta = np.zeros_like(values)
        np.add.at(delta, index, weights[:, :, :, None]*error[:, :, None])
        values += 1.32*delta/np.maximum(total[:, None], 1.e-8)
    rgb.reshape(-1, 3)[pixels] = np.rint(np.clip(values, 0., 255.))
    # On a seam the two tangent frames can oppose one another. Reduce the
    # perturbation locally instead of copying a flipped normal across it.
    n = normals.reshape(-1, 3)[pixels].astype(float)/127.5-1.
    n[:, :2] *= 1.-.75*ease(0., 3., total[:, None])
    n /= np.linalg.norm(n, axis=1, keepdims=True)
    normals.reshape(-1, 3)[pixels] = np.rint(127.5*(n+1.))


def finish(body, color, normal):
    """After KasperDrape.finish and before KasperSkin.finish. RGB in and out."""
    if any(sheet.size != SIZE or sheet.mode != 'RGB' for sheet in (color, normal)):
        raise ValueError('Unexpected melange atlas')
    panels, xyz = _charts(body)
    live = xyz[:, :, 1] > 0.
    points = xyz[live]
    x, y, z = points.T
    relief, thread = _stitch(body, panels, points)
    rng = np.random.default_rng(35342)
    # The courses dip around the abdomen and skew over the upper arms.
    # Resolve groups of fibres, not individual sub-texel cotton loops.
    drop = ease(1310., 1100., y)*ease(240., 45., abs(x))
    sleeve = ease(225., 314., abs(x))*ease(1220., 1290., y)
    row = y+7.*drop-6.*sleeve+.024*x+.7*np.sin(.042*x+.021*z)
    row += 1.9*np.sin(.014*x+.018*z)+.19*_folds(x, y, z)
    cloud = _yarn(x, row, z, 57., 19., rng)
    slub = _yarn(x, row, z, 19., 2., rng)
    fleck = _yarn(x, row, z, 7., 1.72, rng)
    fine = rng.standard_normal(len(x)).astype('f4')
    # Longer runs of unevenly dyed yarn break into small bright and dark
    # tufts. Retain the pressed seams and existing cotton normal map.
    x0, y0, x1, y1 = _BOX
    rgb, normals = np.array(color), np.array(normal)
    base = rgb[y0:y1, x0:x1][live, 0].astype('f4')
    wear = np.clip(.43*(base-195.), -14., 21.)
    tint = 4.2*cloud+10.2*slub+7.3*fleck+3.1*fine+3.4*slub*abs(slub)
    tint += wear+104.*thread
    grey = [167., 165., 164.]+tint[:, None]
    grey += cloud[:, None]*[1.1, .1, -.85]

    height = np.zeros(live.shape, 'f4')
    height[live] = relief+.084*slub+.092*fleck+.034*fine
    slopes = []
    for axis in (1, 0):
        step = np.linalg.norm(np.gradient(xyz, axis=axis), axis=2)
        valid = ((step > .25) & (step < 5.) & np.roll(live, 1, axis)
                 & np.roll(live, -1, axis))
        slope = np.where(valid, np.gradient(height, axis=axis)/np.maximum(.25, step), 0.)
        slopes.append(slope[live])
    # Retain OpenGL green here. The UE importer flips it exactly once.
    n = normals[y0:y1, x0:x1][live].astype('f4')/127.5-1.
    # The baked underarm turn already approaches a 41 degree tilt. Fade
    # the added fibre relief on those steep texels to avoid doubling it.
    gain = ease(.84, .92, n[:, 2])
    n[:, 0] -= slopes[0]*gain
    n[:, 1] += slopes[1]*gain
    n /= np.maximum(.01, np.linalg.norm(n, axis=1, keepdims=True))
    patch = np.zeros((*live.shape, 6), 'u1')
    patch[live] = np.clip(np.rint(np.column_stack((grey, 127.5*(n+1.)))), 0, 255)
    _bleed(patch, live, count=7)
    rgb[y0:y1, x0:x1][live] = patch[live, :3]
    normals[y0:y1, x0:x1][live] = patch[live, 3:]
    _join(body, rgb, normals)
    return Image.fromarray(rgb), Image.fromarray(normals)
