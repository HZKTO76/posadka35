"""Run from unreal/. No engine or user photos needed. Distances in mm."""
from pathlib import Path
import unittest

import KasperHead
import KasperSpecs
import numpy as np
from scipy.spatial import cKDTree


def _bounds(mesh):
    lo, hi = mesh.min(1), mesh.max(1)
    return (hi+lo)*.5, (hi-lo)*.5


def _pairs(a, b, margin):
    ac, ar = _bounds(a)
    bc, br = _bounds(b)
    atree = cKDTree(ac)
    scale = np.ceil(np.log2(np.maximum(1., br.max(1))))
    for level in np.unique(scale):
        ids = np.flatnonzero(scale == level)
        bt = cKDTree(bc[ids])
        neighbours = atree.sparse_distance_matrix(bt, ar.max()+2.**level+margin, p=np.inf,
                                                 output_type='coo_matrix')
        rows, cols = neighbours.row, ids[neighbours.col]
        mask = np.all(np.abs(ac[rows]-bc[cols]) < ar[rows]+br[cols]+margin, axis=1)
        if mask.any():
            yield a[rows[mask]], b[cols[mask]]


def _edge_axes(u, v):
    # In a vertex/edge closest pair, neither face normal nor the
    # edge/edge cross products need to point along the separation.
    for i in range(3):
        edge = v[:, i-1]-v[:, i]
        length2 = np.maximum((edge*edge).sum(1), 1.e-24)
        for j in range(3):
            delta = u[:, j]-v[:, i]
            t = ((delta*edge).sum(1)/length2).clip(0., 1.)
            yield delta-edge*t[:, None]


def _clearance(a, b, margin, *, vertex_edges=False):
    """Lower bound in mm. Reject every pair lacking a separating axis, even
    coplanar. Prune only AABBs already separated by at least margin."""
    result = margin
    for x, y in _pairs(a, b, margin):
        u, v = np.roll(x, 1, axis=1)-x, np.roll(y, 1, axis=1)-y
        normals = [np.cross(e[:, 0], e[:, 1]) for e in (u, v)]
        diff = np.full(len(x), -np.inf)
        axes = normals + [np.cross(u[:, i], v[:, j]) for i in range(3) for j in range(3)]
        if vertex_edges:
            axes.extend(_edge_axes(x, y))
            axes.extend(_edge_axes(y, x))
        for axis in axes:
            size = np.linalg.norm(axis, axis=1)
            axis /= np.maximum(size[:, None], 1.e-12)
            px = np.einsum('ijk,ik->ij', x, axis)
            py = np.einsum('ijk,ik->ij', y, axis)
            diff = np.maximum(diff, np.maximum(py.min(1)-px.max(1), px.min(1)-py.max(1)))
        result = min(result, diff.min())
    return result


class GlassesTest(unittest.TestCase):
    path = Path('../ppl/kasper_cine.json')

    @classmethod
    def setUpClass(cls):
        cls.head = KasperHead.decode(cls.path)
        cls.mesh = KasperSpecs.build(cls.head)
        m = cls.mesh
        mesh = m['positions'].astype('f8')[m['triangles']]*1000
        start = 0
        cls.parts = {}
        for label, _, f, _ in KasperSpecs._parts(cls.head):
            cls.parts.setdefault(label, []).append(mesh[start:start+len(f)])
            start += len(f)
        if start != len(mesh):
            raise ValueError('Glasses layer changed')

    def test_layer(self):
        m = self.mesh
        n = len(m['positions'])
        f = m['triangles']
        self.assertLess(len(f), 20000)
        self.assertLess(n, 160000)
        for key, cols, dtype in [('positions', 3, '<f4'), ('normals', 3, '<f4'), ('uv', 2, '<f4'),
                                 ('triangles', 3, '<i4'), ('joints', 4, 'u1'), ('weights', 4, 'u1'),
                                 ('colors', 4, 'u1')]:
            self.assertEqual(m[key].shape, (len(f) if key == 'triangles' else n, cols))
            self.assertEqual(m[key].dtype, np.dtype(dtype))
            self.assertTrue(np.isfinite(m[key]).all())
        self.assertEqual(f.min(), 0)
        self.assertEqual(f.max(), n-1)
        self.assertTrue((m['weights'] == [255, 0, 0, 0]).all())
        self.assertTrue((m['joints'] == [4, 0, 0, 0]).all())
        self.assertTrue((np.abs(m['uv']) <= 1).all())
        np.testing.assert_allclose(np.linalg.norm(m['normals'], axis=1), 1., atol=1.e-6)
        p, q, r = m['positions'][f].astype(float).transpose(1, 0, 2)*1000
        area = np.cross(q-p, r-p)
        self.assertGreater(np.linalg.norm(area, axis=1).min(), .01)
        self.assertGreater((KasperSpecs._unit(area)*m['normals'][f].mean(1)).sum(1).min(), .4)
        # Every edge must have exactly two incident faces and opposite winding.
        edges = np.stack((f, np.roll(f, 1, axis=1)), axis=-1).reshape(-1, 2)
        ids = edges[:, 0].astype('i8')*n + edges[:, 1]
        reverse = edges[:, 1].astype('i8')*n + edges[:, 0]
        self.assertEqual(len(np.unique(ids)), len(ids))
        np.testing.assert_array_equal(np.sort(ids), np.sort(reverse))
        print(n, 'vertices', len(f), 'triangles, closed components')

    def test_joinery(self):
        joins = [('bridge', 'rim'), ('lens', 'rim'), ('rim', 'prong'), ('pad', 'prong'),
                 ('rim', 'hinge'), ('hinge', 'pin'), ('pin', 'screw'), ('pin', 'arm'), ('arm', 'tip')]
        for i in (0, 1):
            for a, b in joins:
                x, y = self.parts[a][i if a != 'bridge' else 0], self.parts[b][i]
                self.assertLess(_clearance(x, y, .01), 0., (a, b, i))

    def test_head_space(self):
        # Conservative lower bounds, capped at the search margins. A negative
        # value would indicate a possible intersection. No fixed-vertex-only
        # samples and no assumption of symmetry between the two sides.
        sets = {'lens': (6., 3.), 'rim': (5., 2.5), 'pad': (1., .05), 'tip': (1., .05),
                'hardware': (2., 1.)}
        chunks = {k: np.concatenate(v) for k, v in self.parts.items() if k in sets}
        chunks['hardware'] = np.concatenate([m for k, v in self.parts.items() if k not in sets for m in v])
        for mode in ('neutral', 'half', 'blink', 'smile', 'sneer', 'squint', 'browDn', 'noseIn'):
            if mode == 'neutral':
                h = self.head
            else:
                key, value = ('blink', .5) if mode == 'half' else (mode, 1.)
                suffixes = [''] if key == 'noseIn' else ['L', 'R']
                h = KasperHead.decode(self.path, {key+s: value for s in suffixes})
            skin = h['positions'].astype('f8')[h['triangles']]*1000
            distances = []
            for k, (cap, threshold) in sets.items():
                d = _clearance(chunks[k], skin, cap)
                distances.append(f'{k} {d:.4f}')
                if mode in ('neutral', 'half', 'blink'):
                    threshold = {'lens': 5., 'rim': 4.}.get(k, threshold)
                self.assertGreater(d, threshold, (mode, k))
            print(mode, 'mm lower bounds', ', '.join(distances))

    def test_foreign_bind(self):
        bad = dict(self.head, eyes=dict(centers=self.head['eyes']['centers']+.0005))
        with self.assertRaises(ValueError):
            KasperSpecs.build(bad)


if __name__ == '__main__':
    unittest.main()
