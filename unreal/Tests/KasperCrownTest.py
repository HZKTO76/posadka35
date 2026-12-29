"""Outdoor crown deformation and strand continuity. Run from unreal/."""
import unittest

import numpy as np

import KasperBake
import KasperCrown
import KasperForelock
import KasperGroom
from KasperGroomTest import hits
from KasperWispsTest import _groups, _turn


class CrownTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        source, closed = KasperBake.expressions('../ppl/kasper_cine.json')
        cls.source = source
        cls.opened, cls.closed = map(KasperCrown.fit, (source, closed))
        cls.base = KasperBake.groom(source, 'scalp')
        for array in cls.base.values():
            array.flags.writeable = False
        cls.layer = KasperForelock.fit(source, cls.base, crown=cls.opened)

    def test_cage(self):
        head, original = self.opened, self.source
        ids = head['source_vertex']
        first = np.unique(ids, return_index=True)[1]
        np.testing.assert_array_equal(head['positions'], head['positions'][first][ids])
        low = original['positions'][:, 1] <= 1.692
        np.testing.assert_array_equal(head['positions'][low], original['positions'][low])
        np.testing.assert_array_equal(head['positions'][:, [0, 2]], original['positions'][:, [0, 2]])
        np.testing.assert_array_equal(head['triangles'], original['triangles'])
        np.testing.assert_allclose(np.linalg.norm(head['normals'], axis=1), 1., atol=2.e-6)
        shift = (original['positions']-head['positions'])[:, 1]*1000.
        self.assertTrue(13.99 < shift.max() < 14.01 and shift.min() >= 0.)
        self.assertTrue(1.759 < head['positions'][:, 1].max() < 1.762)

    def test_guide_frames(self):
        # Keep the old guide identity when selecting which 288 strips to
        # subdivide. No extra mesh or material pass is needed.
        layer = self.layer
        again = KasperForelock.fit(self.source, self.base, crown=self.opened)
        for key in layer:
            np.testing.assert_array_equal(again[key], layer[key])
            self.assertTrue(np.isfinite(layer[key]).all())
        np.testing.assert_array_equal(layer['strand_ids'], self.base['strand_ids'])
        self.assertEqual(len(layer['positions']), 8219*8+288*12)
        self.assertEqual(len(layer['triangles']), 8219*6+288*12)
        for index, mesh in _groups(layer):
            p = mesh['positions'][index].astype(float)
            self.assertLess(_turn(p.mean(2)), 28.)
            self.assertTrue((np.diff(np.linalg.norm(p[:, :, 1]-p[:, :, 0], axis=2), axis=1) < 0.).all())
            for head in (self.opened, self.closed):
                self.assertFalse(hits(head, mesh).any())

    def test_grazing_roots(self):
        # A positive slope against the interpolated normal can still point
        # inside the triangle. Check the actual first span, including the
        # inserted station on a high-curvature strand.
        layer = self.layer
        guide = self.opened['hair']['scalp']
        for index, mesh in _groups(layer):
            ids = mesh['strand_ids']
            tri = self.opened['triangles'][guide['triangle'][ids]]
            a, b, c = self.opened['positions'][tri].astype(float).transpose(1, 0, 2)
            n = KasperGroom._unit(np.cross(b-a, c-a))
            path = layer['positions'][index].astype(float).mean(2)
            step = path[:, 1]-path[:, 0]
            self.assertGreater((n*step).sum(1).min(), 0.)


if __name__ == '__main__':
    unittest.main()
