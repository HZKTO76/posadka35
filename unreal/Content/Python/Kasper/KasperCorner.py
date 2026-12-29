"""Unfold the doubled-back medial upper margins of Kasper's open eyelids.

Apply to the open result of KasperLids.fit, before binding eyelashes.
The closing pose has its own, displaced margin and contact constraints.
"""
import numpy as np

from KasperHead import _normals


def _folds(xyz, centres):
    # Endpoints of the creased strips relative to each original eye, in mm.
    # The skin on either side is close in space but far apart along the mesh.
    strips = (((-10.35, .12, 10.68), (-6.45, 2., 14.4)),
              ((11.47, -.2, 11.), (7.25, 1.78, 14.45)))
    near = np.zeros(len(xyz), bool)
    for centre, (a, b) in zip(centres, strips):
        edge = np.subtract(b, a)
        d = xyz-centre-a
        t = np.clip((d@edge)/(edge@edge), 0., 1.)
        near |= np.linalg.norm(d-edge*t[:, None], axis=1) < .55
    return near


def fit(head):
    ids = head['source_vertex']
    src, first = np.unique(ids, return_index=True)
    if not np.array_equal(src, np.arange(len(src))):
        raise ValueError('Unknown Kasper head indexing')
    xyz = head['positions'][first].astype(float)*1000.
    centres = np.asarray(head['eyes']['centers'], dtype=float)*1000.
    near = _folds(xyz, centres)
    # Propagate along original subdivided quad edges. Never smooth across
    # the triangulation diagonal, a UV split or the opposing eyelid.
    quads = ids[head['triangles'].reshape(-1, 6)[:, [0, 1, 2, 5]]]
    i, j = quads.ravel(), np.roll(quads, 1, axis=1).ravel()
    rings = 2
    distance = np.where(near, 0, rings)
    for _ in range(rings-1):
        np.minimum.at(distance, i, distance[j]+1)
    active = distance < rings
    keep = active[i]
    i, j = i[keep], j[keep]
    # Weights stay in the original pose so a short edge cannot collapse
    # into its neighbour as the overlapping fold is relaxed.
    weight = 1./np.linalg.norm(xyz[j]-xyz[i], axis=1)
    total = np.bincount(i, weights=weight, minlength=len(xyz))
    gain = .5*(1.-distance[active]/rings)/total[active]
    for _ in range(11):
        delta = np.zeros_like(xyz)
        np.add.at(delta, i, (xyz[j]-xyz[i])*weight[:, None])
        xyz[active] += gain[:, None]*delta[active]

    positions = (xyz[ids]*.001).astype('f4')
    dirty = np.zeros(len(first), bool)
    dirty[quads[active[quads].any(axis=1)]] = True
    normals = head['normals'].copy()
    normals[dirty[ids]] = _normals(xyz, quads)[ids[dirty[ids]]]
    return dict(head, positions=positions, normals=normals)
