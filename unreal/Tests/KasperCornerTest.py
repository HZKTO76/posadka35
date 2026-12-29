"""Run from unreal/ with PYTHONPATH=Content/Python/Kasper and NumPy/SciPy."""
import unittest
import numpy as np

import KasperContour
import KasperCorner
import KasperEyes
import KasperGroom
import KasperHead
import KasperLids

from KasperGroomTest import hits
from KasperLidsTest import _opening
from KasperStanceTest import crossings


class Corner(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        def posed(**weights):
            pose = dict(smileL=.16, smileR=.13, **weights)
            raw = KasperHead.decode('../ppl/kasper_cine.json', pose)
            return KasperContour.fit(KasperHead.portrait(raw))

        opened = posed()
        closed = KasperEyes.close_lids(opened, posed(blinkL=1., blinkR=1.))
        cls.before = KasperLids.fit(opened)
        cls.shut = KasperLids.fit(closed)
        cls.after = KasperCorner.fit(cls.before)

    def test_unfold(self):
        a, b = self.before, self.after
        xyz = a['positions'].astype(float)
        tri = a['triangles']
        shift = np.linalg.norm((b['positions']-xyz)*1000., axis=1)
        centres = a['eyes']['centers']
        distance = np.linalg.norm(xyz[:, None]-centres, axis=2).min(1)
        self.assertLess(shift.max(), .4)
        self.assertTrue((distance[shift > 0.] < .021).all())
        mask = (distance[tri] < .021).any(1)
        old, new = [crossings(dict(m, triangles=tri[mask])) for m in (a, b)]
        print('Open eyelids', len(old), '->', len(new), 'max mm', round(shift.max(), 6))
        self.assertEqual(len(old), 64)
        self.assertEqual(len(new), 0)
        # The old normals folded inwards at the crease. Require each
        # corrected triangle to face all three of its own vertex normals.
        active = tri[(shift[tri] > 0.).any(axis=1)]
        x, y, z = b['positions'][active].astype(float).transpose(1, 0, 2)
        areas = np.cross(y-x, z-x)
        facing = np.einsum('ij,ikj->ik', areas, b['normals'][active])
        self.assertTrue((facing > 0.).all())

    def test_attributes_and_aperture(self):
        a, b = self.before, self.after
        for key in ('triangles', 'source_vertex', 'joints', 'weights', 'ao', 'uv'):
            np.testing.assert_array_equal(a[key], b[key])
        _, ix, ids = np.unique(a['source_vertex'], return_index=True, return_inverse=True)
        np.testing.assert_array_equal(b['positions'], b['positions'][ix[ids.ravel()]])
        eyes = KasperEyes.build(a['eyes'])
        for side in range(2):
            x0, y0, area0, h0 = _opening(a, eyes, side)
            x, y, area, h = _opening(b, eyes, side)
            self.assertLess(abs(x-x0), .05)
            self.assertLess(abs(y-y0), .05)
            self.assertLess(abs(area-area0), .6)
            self.assertLess(abs(h-h0), .2)

    def test_lash_roots(self):
        b = self.after
        lashes, _ = KasperGroom.lash_pair(b, self.shut)
        guide = b['hair']['lash']
        indices = b['triangles'][guide['triangle']]
        p = b['positions'][indices].astype(float)
        target = np.einsum('ij,ijk->ik', guide['barycentric'], p)
        roots = lashes['positions'].reshape(-1, 3, 2, 3)[:, 0].astype(float).mean(1)
        self.assertLess(np.linalg.norm(roots-target, axis=1).max(), 5.e-7)
        self.assertFalse(hits(b, lashes).any())
        self.assertFalse(hits(KasperEyes.build(b['eyes']), lashes).any())


if __name__ == '__main__':
    unittest.main()
